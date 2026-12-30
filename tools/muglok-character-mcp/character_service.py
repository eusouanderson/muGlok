"""Service layer for MuGlok Character Editor MCP.

Uses OpenMU's loopback-only live API (http://127.0.0.1:5080/api/local/characters)
for safe reads and login-server-reserved offline character edits, with automatic
PostgreSQL read-only fallback via tools/pg-muglok.sh when OpenMU is stopped.
"""

from __future__ import annotations

import json
import os
import subprocess
import urllib.error
import urllib.parse
import urllib.request
from typing import Any, Callable

DEFAULT_API_BASE = os.environ.get(
    "OPENMU_LOCAL_CHARACTER_API_URL",
    "http://127.0.0.1:5080/api/local/characters",
).rstrip("/")
DEFAULT_PG_SCRIPT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "pg-muglok.sh"))

MAX_STAT = 65535
MAX_POINTS = 10_000_000
MAX_RESETS = 1_000_000


def clean_localized(raw: str | None) -> str:
    if not raw:
        return ""
    idx = raw.find("||")
    return (raw[:idx] if idx >= 0 else raw).strip()


def _sql_literal(value: str) -> str:
    return "'" + value.replace("'", "''") + "'"


def validate_edit_patch(patch: dict[str, Any]) -> None:
    if "level" in patch and patch["level"] is not None:
        lv = int(patch["level"])
        if lv < 1 or lv > 16_000_000:
            raise ValueError("level deve estar entre 1 e 16000000.")
    if "masterLevel" in patch and patch["masterLevel"] is not None:
        ml = int(patch["masterLevel"])
        if ml < 0 or ml > 1000:
            raise ValueError("master_level deve estar entre 0 e 1000.")
    if "resets" in patch and patch["resets"] is not None:
        rs = int(patch["resets"])
        if rs < 0 or rs > MAX_RESETS:
            raise ValueError(f"resets deve estar entre 0 e {MAX_RESETS}.")
    for key in ("levelUpPoints", "masterLevelUpPoints"):
        if key in patch and patch[key] is not None:
            val = int(patch[key])
            if val < 0 or val > MAX_POINTS:
                raise ValueError(f"{key} deve estar entre 0 e {MAX_POINTS}.")
    for key in ("strength", "agility", "vitality", "energy", "leadership"):
        if key in patch and patch[key] is not None:
            val = int(patch[key])
            if val < 0 or val > MAX_STAT:
                raise ValueError(f"{key} deve estar entre 0 e {MAX_STAT}.")
    for key in ("x", "y"):
        if key in patch and patch[key] is not None:
            val = int(patch[key])
            if val < 0 or val > 255:
                raise ValueError(f"{key} deve estar entre 0 e 255.")
    if "renameTo" in patch and patch["renameTo"] is not None:
        name = str(patch["renameTo"]).strip()
        if not (1 <= len(name) <= 10) or any(ord(c) < 33 or ord(c) > 126 for c in name):
            raise ValueError("rename_to deve ter entre 1 e 10 caracteres ASCII sem espacos.")
    if "legacyAvailablePoints" in patch and patch["legacyAvailablePoints"] is not None:
        lp = int(patch["legacyAvailablePoints"])
        if lp < 0 or lp > 65535:
            raise ValueError("legacy_available_points deve estar entre 0 e 65535.")


class CharacterServiceError(RuntimeError):
    """Raised when a character editor operation fails."""


class CharacterEditorService:
    """Facade over OpenMU loopback character API with read-only PostgreSQL fallback."""

    def __init__(
        self,
        api_base: str = DEFAULT_API_BASE,
        pg_script: str = DEFAULT_PG_SCRIPT,
        http_caller: Callable[[str, str, dict[str, Any] | None], tuple[int, dict[str, Any]]] | None = None,
        psql_runner: Callable[[str], str] | None = None,
    ) -> None:
        self.api_base = api_base.rstrip("/")
        self.pg_script = pg_script
        self._http_caller = http_caller or self._default_http_call
        self._psql_runner = psql_runner or self._default_psql_run

    def _default_http_call(self, method: str, path: str, body: dict[str, Any] | None = None) -> tuple[int, dict[str, Any]]:
        url = f"{self.api_base}{path}"
        data = json.dumps(body).encode("utf-8") if body is not None else None
        headers = {"Accept": "application/json"}
        if data is not None:
            headers["Content-Type"] = "application/json"
        req = urllib.request.Request(url, data=data, headers=headers, method=method)
        try:
            with urllib.request.urlopen(req, timeout=10) as resp:
                raw = resp.read().decode("utf-8", "replace")
                return resp.status, (json.loads(raw) if raw.strip() else {})
        except urllib.error.HTTPError as err:
            raw = err.read().decode("utf-8", "replace")
            try:
                parsed = json.loads(raw) if raw.strip() else {"error": raw}
            except json.JSONDecodeError:
                parsed = {"error": raw or f"HTTP {err.code}"}
            return err.code, parsed

    def _default_psql_run(self, sql: str) -> str:
        proc = subprocess.run(
            ["bash", self.pg_script, "psql", "-tA", "-F", "\t", "-v", "ON_ERROR_STOP=1", "-c", sql],
            capture_output=True,
            text=True,
            timeout=15,
            check=False,
        )
        if proc.returncode != 0:
            raise CharacterServiceError(proc.stderr.strip() or f"psql exited with {proc.returncode}")
        return proc.stdout

    def _try_api(self, method: str, path: str, body: dict[str, Any] | None = None) -> dict[str, Any] | None:
        try:
            status, payload = self._http_caller(method, path, body)
        except (urllib.error.URLError, TimeoutError, ConnectionError, OSError):
            return None
        if status >= 400:
            raise CharacterServiceError(payload.get("error") or f"Erro HTTP {status}: {payload}")
        return payload

    def list_accounts(self, search: str = "", limit: int = 50) -> dict[str, Any]:
        qs = urllib.parse.urlencode({"search": search, "limit": max(1, min(100, int(limit)))})
        live = self._try_api("GET", f"/accounts?{qs}")
        if live is not None:
            live["source"] = "live_api"
            return live

        where = ""
        if search.strip():
            like = _sql_literal(f"%{search.strip()}%")
            where = f'WHERE lower(a."LoginName") LIKE lower({like}) OR lower(a."EMail") LIKE lower({like})'
        sql = (
            'SELECT a."Id", a."LoginName", a."EMail", a."State", a."WCoinC", a."WCoinP", a."GoblinPoints", '
            'COALESCE((SELECT string_agg(c."Name", \',\' ORDER BY c."CharacterSlot") '
            'FROM data."Character" c WHERE c."AccountId" = a."Id"), \'\') '
            f'FROM data."Account" a {where} ORDER BY a."LoginName" LIMIT {max(1, min(100, int(limit)))};'
        )
        out = self._psql_runner(sql)
        accounts = []
        for line in out.splitlines():
            p = line.split("\t")
            if len(p) >= 8:
                chars = [x for x in p[7].split(",") if x]
                accounts.append({
                    "id": p[0],
                    "loginName": p[1],
                    "email": p[2],
                    "state": p[3],
                    "online": False,
                    "wCoinC": int(p[4]),
                    "wCoinP": int(p[5]),
                    "goblinPoints": int(p[6]),
                    "characterCount": len(chars),
                    "characters": chars,
                })
        return {"total": len(accounts), "accounts": accounts, "source": "postgres_offline"}

    def get_account_characters(self, login_name: str) -> dict[str, Any]:
        if not login_name.strip():
            raise ValueError("login_name e obrigatorio.")
        encoded = urllib.parse.quote(login_name.strip(), safe="")
        live = self._try_api("GET", f"/accounts/{encoded}")
        if live is not None:
            live["source"] = "live_api"
            return live

        sql_acc = (
            'SELECT a."Id", a."LoginName", a."EMail", a."State", COALESCE(v."Money", 0), a."IsVaultExtended", '
            'a."WCoinC", a."WCoinP", a."GoblinPoints" '
            'FROM data."Account" a LEFT JOIN data."ItemStorage" v ON v."Id" = a."VaultId" '
            f'WHERE lower(a."LoginName") = lower({_sql_literal(login_name.strip())}) LIMIT 1;'
        )
        acc_lines = self._psql_runner(sql_acc).strip().splitlines()
        if not acc_lines:
            raise CharacterServiceError(f"Conta '{login_name}' nao encontrada.")
        a = acc_lines[0].split("\t")
        sql_chars = (
            'SELECT c."Id", c."CharacterSlot", c."Name", cc."Number", cc."Name", c."LevelUpPoints", '
            'COALESCE(inv."Money", 0), g."Number", g."Name", c."PositionX", c."PositionY", '
            'c."CharacterStatus", c."State" '
            'FROM data."Character" c '
            'JOIN config."CharacterClass" cc ON cc."Id" = c."CharacterClassId" '
            'LEFT JOIN data."ItemStorage" inv ON inv."Id" = c."InventoryId" '
            'LEFT JOIN config."GameMapDefinition" g ON g."Id" = c."CurrentMapId" '
            f'WHERE c."AccountId" = {_sql_literal(a[0])} ORDER BY c."CharacterSlot";'
        )
        chars = []
        for line in self._psql_runner(sql_chars).splitlines():
            p = line.split("\t")
            if len(p) >= 13:
                chars.append({
                    "id": p[0],
                    "slot": int(p[1]),
                    "name": p[2],
                    "classNumber": int(p[3]),
                    "className": clean_localized(p[4]),
                    "levelUpPoints": int(p[5]),
                    "money": int(p[6]),
                    "mapNumber": int(p[7]) if p[7] else None,
                    "mapName": clean_localized(p[8]),
                    "x": int(p[9]),
                    "y": int(p[10]),
                    "characterStatus": p[11],
                    "heroState": p[12],
                })
        return {
            "id": a[0],
            "loginName": a[1],
            "email": a[2],
            "state": a[3],
            "online": False,
            "vaultMoney": int(a[4]),
            "isVaultExtended": a[5] == "t",
            "wCoinC": int(a[6]),
            "wCoinP": int(a[7]),
            "goblinPoints": int(a[8]),
            "characters": chars,
            "source": "postgres_offline",
        }

    def get_character(self, character_name: str) -> dict[str, Any]:
        if not character_name.strip():
            raise ValueError("character_name e obrigatorio.")
        encoded = urllib.parse.quote(character_name.strip(), safe="")
        live = self._try_api("GET", f"/{encoded}")
        if live is not None:
            live["source"] = "live_api"
            return live

        sql = (
            'SELECT a."LoginName", c."Id", c."CharacterSlot", c."Name", cc."Number", cc."Name", '
            'c."Experience", c."MasterExperience", c."LevelUpPoints", c."MasterLevelUpPoints", '
            'COALESCE(inv."Money", 0), g."Number", g."Name", c."PositionX", c."PositionY", '
            'c."CharacterStatus", c."State", c."PlayerKillCount" '
            'FROM data."Character" c '
            'JOIN data."Account" a ON a."Id" = c."AccountId" '
            'JOIN config."CharacterClass" cc ON cc."Id" = c."CharacterClassId" '
            'LEFT JOIN data."ItemStorage" inv ON inv."Id" = c."InventoryId" '
            'LEFT JOIN config."GameMapDefinition" g ON g."Id" = c."CurrentMapId" '
            f'WHERE lower(c."Name") = lower({_sql_literal(character_name.strip())}) LIMIT 1;'
        )
        lines = self._psql_runner(sql).strip().splitlines()
        if not lines:
            raise CharacterServiceError(f"Personagem '{character_name}' nao encontrado.")
        p = lines[0].split("\t")
        return {
            "accountLogin": p[0],
            "online": False,
            "id": p[1],
            "slot": int(p[2]),
            "name": p[3],
            "classNumber": int(p[4]),
            "className": clean_localized(p[5]),
            "experience": int(p[6]),
            "masterExperience": int(p[7]),
            "levelUpPoints": int(p[8]),
            "masterLevelUpPoints": int(p[9]),
            "money": int(p[10]),
            "mapNumber": int(p[11]) if p[11] else None,
            "mapName": clean_localized(p[12]),
            "x": int(p[13]),
            "y": int(p[14]),
            "characterStatus": p[15],
            "heroState": p[16],
            "playerKillCount": int(p[17]),
            "source": "postgres_offline",
        }

    def list_character_classes(self) -> dict[str, Any]:
        live = self._try_api("GET", "/classes")
        if live is not None:
            live["source"] = "live_api"
            return live

        out = self._psql_runner(
            'SELECT "Number", "Name", "CanGetCreated", "IsMasterClass" '
            'FROM config."CharacterClass" ORDER BY "Number";'
        )
        classes = []
        for line in out.splitlines():
            p = line.split("\t")
            if len(p) >= 4:
                classes.append({
                    "number": int(p[0]),
                    "name": clean_localized(p[1]),
                    "canGetCreated": p[2] == "t",
                    "isMasterClass": p[3] == "t",
                })
        return {"classes": classes, "source": "postgres_offline"}

    def list_items(self, search: str = "", item_group: int | None = None, limit: int = 50) -> dict[str, Any]:
        params: dict[str, Any] = {"search": search, "limit": max(1, min(200, int(limit)))}
        if item_group is not None:
            params["itemGroup"] = int(item_group)
        qs = urllib.parse.urlencode(params)
        live = self._try_api("GET", f"/items?{qs}")
        if live is not None:
            live["source"] = "live_api"
            return live

        where = ["1=1"]
        if item_group is not None:
            where.append(f'"Group" = {int(item_group)}')
        if search.strip():
            s = search.strip()
            if s.isdigit():
                where.append(f'("Number" = {int(s)} OR lower("Name") LIKE lower({_sql_literal("%" + s + "%")}))')
            else:
                where.append(f'lower("Name") LIKE lower({_sql_literal("%" + s + "%")})')
        sql = (
            'SELECT "Group", "Number", "Name", "Width", "Height", "MaximumItemLevel", ("SkillId" IS NOT NULL) '
            f'FROM config."ItemDefinition" WHERE {" AND ".join(where)} '
            f'ORDER BY "Group", "Number" LIMIT {max(1, min(200, int(limit)))};'
        )
        items = []
        for line in self._psql_runner(sql).splitlines():
            p = line.split("\t")
            if len(p) >= 7:
                items.append({
                    "group": int(p[0]),
                    "number": int(p[1]),
                    "name": clean_localized(p[2]),
                    "width": int(p[3]),
                    "height": int(p[4]),
                    "maxLevel": int(p[5]),
                    "hasSkill": p[6] == "t",
                })
        return {"items": items, "source": "postgres_offline"}

    def edit_character(self, character_name: str, **fields: Any) -> dict[str, Any]:
        if not character_name.strip():
            raise ValueError("character_name e obrigatorio.")
        key_map = {
            "level": "level",
            "master_level": "masterLevel",
            "resets": "resets",
            "experience": "experience",
            "master_experience": "masterExperience",
            "level_up_points": "levelUpPoints",
            "master_level_up_points": "masterLevelUpPoints",
            "strength": "strength",
            "agility": "agility",
            "vitality": "vitality",
            "energy": "energy",
            "leadership": "leadership",
            "money": "money",
            "vault_money": "vaultMoney",
            "map": "map",
            "x": "x",
            "y": "y",
            "character_class": "characterClass",
            "character_status": "characterStatus",
            "state": "state",
            "player_kill_count": "playerKillCount",
            "legacy_available_points": "legacyAvailablePoints",
            "rename_to": "renameTo",
            "kick_if_online": "kickIfOnline",
        }
        payload: dict[str, Any] = {}
        for snake, val in fields.items():
            if val is not None and snake in key_map:
                payload[key_map[snake]] = val
        validate_edit_patch(payload)

        encoded = urllib.parse.quote(character_name.strip(), safe="")
        live = self._try_api("PUT", f"/{encoded}", payload)
        if live is None:
            raise CharacterServiceError(
                "OpenMU precisa estar em execucao (porta local 5080) para editar personagens com seguranca de sessao online."
            )
        live["source"] = "live_api"
        return live

    def add_item_to_character(
        self,
        character_name: str,
        group: int | None = None,
        number: int | None = None,
        item_search: str | None = None,
        level: int = 0,
        luck: bool = False,
        skill: bool = False,
        option_level: int = 0,
        full_excellent: bool = False,
        ancient: bool = False,
        to_vault: bool = False,
        kick_if_online: bool = False,
    ) -> dict[str, Any]:
        if not character_name.strip():
            raise ValueError("character_name e obrigatorio.")
        if (group is None or number is None) and not (item_search and item_search.strip()):
            raise ValueError("Informe group+number ou item_search.")
        if level < 0 or level > 15:
            raise ValueError("level deve estar entre 0 e 15.")
        if option_level < 0 or option_level > 4:
            raise ValueError("option_level deve estar entre 0 e 4.")

        payload: dict[str, Any] = {
            "group": group,
            "number": number,
            "itemSearch": item_search,
            "level": level,
            "luck": bool(luck),
            "skill": bool(skill),
            "optionLevel": option_level,
            "fullExcellent": bool(full_excellent),
            "ancient": bool(ancient),
            "toVault": bool(to_vault),
            "kickIfOnline": bool(kick_if_online),
        }
        encoded = urllib.parse.quote(character_name.strip(), safe="")
        live = self._try_api("POST", f"/{encoded}/items", payload)
        if live is None:
            raise CharacterServiceError(
                "OpenMU precisa estar em execucao (porta local 5080) para adicionar itens com seguranca."
            )
        live["source"] = "live_api"
        return live

    def remove_item_from_character(
        self,
        character_name: str,
        slot: int,
        from_vault: bool = False,
        kick_if_online: bool = False,
    ) -> dict[str, Any]:
        if not character_name.strip():
            raise ValueError("character_name e obrigatorio.")
        if slot < 0 or slot > 255:
            raise ValueError("slot deve estar entre 0 e 255.")
        encoded = urllib.parse.quote(character_name.strip(), safe="")
        qs = urllib.parse.urlencode({
            "fromVault": str(bool(from_vault)).lower(),
            "kickIfOnline": str(bool(kick_if_online)).lower(),
        })
        live = self._try_api("DELETE", f"/{encoded}/items/{int(slot)}?{qs}")
        if live is None:
            raise CharacterServiceError(
                "OpenMU precisa estar em execucao (porta local 5080) para remover itens com seguranca."
            )
        live["source"] = "live_api"
        return live

    def disconnect_account(self, login_name: str) -> dict[str, Any]:
        if not login_name.strip():
            raise ValueError("login_name e obrigatorio.")
        encoded = urllib.parse.quote(login_name.strip(), safe="")
        live = self._try_api("POST", f"/accounts/{encoded}/disconnect", {})
        if live is None:
            raise CharacterServiceError("OpenMU precisa estar em execucao (porta local 5080) para desconectar contas.")
        live["source"] = "live_api"
        return live
