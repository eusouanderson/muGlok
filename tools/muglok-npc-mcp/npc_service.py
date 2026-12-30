"""Service layer for MuGlok NPC Builder MCP.

Uses OpenMU's loopback-only live API (http://127.0.0.1:5080/api/local/npcs) for
instant hot-spawn + PostgreSQL persistence when the server is running, with
automatic fallback to direct PostgreSQL via tools/pg-muglok.sh when offline.
"""

from __future__ import annotations

import json
import os
import subprocess
import urllib.error
import urllib.parse
import urllib.request
import uuid
from typing import Any, Callable

DEFAULT_API_BASE = os.environ.get("OPENMU_LOCAL_API_URL", "http://127.0.0.1:5080/api/local/npcs").rstrip("/")
DEFAULT_PG_SCRIPT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "pg-muglok.sh"))

DIRECTION_MAP: dict[str, tuple[int, str]] = {
    "0": (0, "Undefined"),
    "undefined": (0, "Undefined"),
    "1": (1, "West"),
    "west": (1, "West"),
    "oeste": (1, "West"),
    "2": (2, "SouthWest"),
    "southwest": (2, "SouthWest"),
    "sudoeste": (2, "SouthWest"),
    "3": (3, "South"),
    "south": (3, "South"),
    "sul": (3, "South"),
    "4": (4, "SouthEast"),
    "southeast": (4, "SouthEast"),
    "sudeste": (4, "SouthEast"),
    "5": (5, "East"),
    "east": (5, "East"),
    "leste": (5, "East"),
    "6": (6, "NorthEast"),
    "northeast": (6, "NorthEast"),
    "nordeste": (6, "NorthEast"),
    "7": (7, "North"),
    "north": (7, "North"),
    "norte": (7, "North"),
    "8": (8, "NorthWest"),
    "northwest": (8, "NorthWest"),
    "noroeste": (8, "NorthWest"),
}


def clean_localized(raw: str | None) -> str:
    if not raw:
        return ""
    idx = raw.find("||")
    return (raw[:idx] if idx >= 0 else raw).strip()


def parse_direction(raw: str | int | None) -> tuple[int, str]:
    if raw is None or str(raw).strip() == "":
        return (3, "South")
    key = str(raw).strip().lower()
    if key in DIRECTION_MAP:
        return DIRECTION_MAP[key]
    raise ValueError(f"Direcao invalida: '{raw}'. Use 0..8 ou North/South/East/West/SouthWest/etc.")


def validate_bounds(x: int, y: int, quantity: int = 1) -> None:
    if not isinstance(x, int) or not isinstance(y, int) or x < 0 or x > 255 or y < 0 or y > 255:
        raise ValueError("Coordenadas X e Y devem ser inteiros entre 0 e 255.")
    if not isinstance(quantity, int) or quantity < 1 or quantity > 50:
        raise ValueError("Quantidade deve ser um inteiro entre 1 e 50.")


def _sql_literal(value: str) -> str:
    return "'" + value.replace("'", "''") + "'"


class NpcServiceError(RuntimeError):
    """Raised when an NPC builder operation fails."""


class NpcBuilderService:
    """Facade over OpenMU live local API with automatic PostgreSQL fallback."""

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
            with urllib.request.urlopen(req, timeout=6) as resp:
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
            raise NpcServiceError(proc.stderr.strip() or f"psql exited with {proc.returncode}")
        return proc.stdout

    def _try_api(self, method: str, path: str, body: dict[str, Any] | None = None) -> dict[str, Any] | None:
        try:
            status, payload = self._http_caller(method, path, body)
        except (urllib.error.URLError, TimeoutError, ConnectionError, OSError):
            return None
        if status >= 400:
            raise NpcServiceError(payload.get("error") or f"Erro HTTP {status}: {payload}")
        return payload

    def list_maps(self) -> dict[str, Any]:
        live = self._try_api("GET", "/maps")
        if live is not None:
            live["source"] = "live_api"
            return live

        out = self._psql_runner(
            'SELECT m."Id", m."Number", m."Name", '
            '(SELECT count(*) FROM config."MonsterSpawnArea" s '
            'JOIN config."MonsterDefinition" d ON d."Id" = s."MonsterDefinitionId" '
            'WHERE s."GameMapId" = m."Id" AND d."ObjectKind" <> 0) '
            'FROM config."GameMapDefinition" m ORDER BY m."Number";'
        )
        maps = []
        for line in out.splitlines():
            parts = line.split("\t")
            if len(parts) >= 4:
                maps.append({
                    "id": parts[0],
                    "number": int(parts[1]),
                    "name": clean_localized(parts[2]),
                    "npcSpawnCount": int(parts[3]),
                })
        return {"maps": maps, "source": "postgres_offline"}

    def list_npc_definitions(self, search: str = "", only_npcs: bool = True) -> dict[str, Any]:
        qs = urllib.parse.urlencode({"search": search, "onlyNpcs": str(only_npcs).lower()})
        live = self._try_api("GET", f"/definitions?{qs}")
        if live is not None:
            live["source"] = "live_api"
            return live

        where = ['"ObjectKind" <> 0'] if only_npcs else ["1=1"]
        if search.strip():
            s = search.strip()
            if s.isdigit():
                where.append(f'"Number" = {int(s)}')
            else:
                where.append(f'lower("Designation") LIKE lower({_sql_literal("%" + s + "%")})')
        sql = (
            'SELECT "Id", "Number", "Designation", "ObjectKind", "NpcWindow" '
            f'FROM config."MonsterDefinition" WHERE {" AND ".join(where)} ORDER BY "Number" LIMIT 100;'
        )
        out = self._psql_runner(sql)
        defs = []
        for line in out.splitlines():
            parts = line.split("\t")
            if len(parts) >= 5:
                defs.append({
                    "id": parts[0],
                    "number": int(parts[1]),
                    "name": clean_localized(parts[2]),
                    "objectKind": parts[3],
                    "npcWindow": parts[4],
                })
        return {"definitions": defs, "source": "postgres_offline"}

    def list_map_npcs(self, map_key: str, only_npcs: bool = True) -> dict[str, Any]:
        qs = urllib.parse.urlencode({"map": map_key, "onlyNpcs": str(only_npcs).lower()})
        live = self._try_api("GET", f"/spawns?{qs}")
        if live is not None:
            live["source"] = "live_api"
            return live

        map_row = self._resolve_map_pg(map_key)
        kind_filter = 'AND d."ObjectKind" <> 0' if only_npcs else ""
        sql = (
            'SELECT s."Id", m."Number", m."Name", d."Number", d."Designation", '
            's."X1", s."Y1", s."X2", s."Y2", s."Direction", s."Quantity" '
            'FROM config."MonsterSpawnArea" s '
            'JOIN config."GameMapDefinition" m ON m."Id" = s."GameMapId" '
            'JOIN config."MonsterDefinition" d ON d."Id" = s."MonsterDefinitionId" '
            f'WHERE m."Id" = {_sql_literal(map_row["id"])} {kind_filter} ORDER BY d."Number", s."X1" LIMIT 250;'
        )
        out = self._psql_runner(sql)
        spawns = []
        for line in out.splitlines():
            parts = line.split("\t")
            if len(parts) >= 11:
                spawns.append({
                    "spawnId": parts[0],
                    "mapNumber": int(parts[1]),
                    "mapName": clean_localized(parts[2]),
                    "npcNumber": int(parts[3]),
                    "npcName": clean_localized(parts[4]),
                    "x1": int(parts[5]),
                    "y1": int(parts[6]),
                    "x2": int(parts[7]),
                    "y2": int(parts[8]),
                    "directionValue": int(parts[9]),
                    "quantity": int(parts[10]),
                })
        return {"spawns": spawns, "source": "postgres_offline"}

    def create_npc_spawn(
        self,
        map_key: str,
        npc_key: str,
        x: int,
        y: int,
        direction: str | int = "South",
        quantity: int = 1,
        allow_monsters: bool = False,
    ) -> dict[str, Any]:
        validate_bounds(x, y, quantity)
        dir_val, dir_name = parse_direction(direction)

        payload = {
            "map": str(map_key),
            "npc": str(npc_key),
            "x": x,
            "y": y,
            "direction": dir_name,
            "quantity": quantity,
            "allowMonsters": allow_monsters,
        }
        live = self._try_api("POST", "/spawns", payload)
        if live is not None:
            live["source"] = "live_api"
            return live

        map_row = self._resolve_map_pg(str(map_key))
        npc_row = self._resolve_npc_pg(str(npc_key), allow_monsters)
        spawn_id = str(uuid.uuid4())
        sql = (
            'INSERT INTO config."MonsterSpawnArea" '
            '("Id", "MonsterDefinitionId", "GameMapId", "X1", "Y1", "X2", "Y2", "Direction", "Quantity", "SpawnTrigger", "WaveNumber") '
            f'VALUES ({_sql_literal(spawn_id)}, {_sql_literal(npc_row["id"])}, {_sql_literal(map_row["id"])}, '
            f'{x}, {y}, {x}, {y}, {dir_val}, {quantity}, 0, 0);'
        )
        self._psql_runner(sql)
        return {
            "spawnId": spawn_id,
            "mapNumber": map_row["number"],
            "mapName": map_row["name"],
            "npcNumber": npc_row["number"],
            "npcName": npc_row["name"],
            "x": x,
            "y": y,
            "direction": dir_name,
            "directionValue": dir_val,
            "quantity": quantity,
            "liveSpawned": False,
            "source": "postgres_offline",
            "note": "OpenMU offline: spawn salvo no PostgreSQL e sera carregado ao iniciar o servidor.",
        }

    def move_npc_spawn(self, spawn_id: str, x: int, y: int, direction: str | int = "South") -> dict[str, Any]:
        validate_bounds(x, y, 1)
        dir_val, dir_name = parse_direction(direction)
        uuid.UUID(spawn_id)

        live = self._try_api("PUT", f"/spawns/{spawn_id}", {"x": x, "y": y, "direction": dir_name})
        if live is not None:
            live["source"] = "live_api"
            return live

        sql = (
            'UPDATE config."MonsterSpawnArea" '
            f'SET "X1"={x}, "Y1"={y}, "X2"={x}, "Y2"={y}, "Direction"={dir_val} '
            f'WHERE "Id"={_sql_literal(spawn_id)};'
        )
        self._psql_runner(sql)
        return {
            "spawnId": spawn_id,
            "x": x,
            "y": y,
            "direction": dir_name,
            "directionValue": dir_val,
            "liveUpdated": False,
            "source": "postgres_offline",
        }

    def delete_npc_spawn(self, spawn_id: str) -> dict[str, Any]:
        uuid.UUID(spawn_id)
        live = self._try_api("DELETE", f"/spawns/{spawn_id}")
        if live is not None:
            live["source"] = "live_api"
            return live

        self._psql_runner(f'DELETE FROM config."MonsterSpawnArea" WHERE "Id"={_sql_literal(spawn_id)};')
        return {"deleted": True, "spawnId": spawn_id, "source": "postgres_offline"}

    def create_ancient_test_shops(
        self,
        map_key: str = "Lorencia",
        coordinates: list[dict[str, int]] | None = None,
        direction: str | int = "South",
    ) -> dict[str, Any]:
        _, dir_name = parse_direction(direction)
        normalized_coords: list[dict[str, int]] | None = None
        if coordinates:
            normalized_coords = []
            for coord in coordinates:
                x = int(coord["x"])
                y = int(coord["y"])
                validate_bounds(x, y, 1)
                normalized_coords.append({"x": x, "y": y})

        payload: dict[str, Any] = {
            "map": str(map_key),
            "direction": dir_name,
        }
        if normalized_coords is not None:
            payload["coordinates"] = normalized_coords

        live = self._try_api("POST", "/ancient-test-shops", payload)
        if live is None:
            raise NpcServiceError("OpenMU precisa estar em execucao (porta local 5080) para criar as lojas Ancient Full.")
        live["source"] = "live_api"
        return live

    def delete_ancient_test_shops(self) -> dict[str, Any]:
        live = self._try_api("DELETE", "/ancient-test-shops")
        if live is None:
            raise NpcServiceError("OpenMU precisa estar em execucao (porta local 5080) para remover as lojas Ancient Full.")
        live["source"] = "live_api"
        return live

    def _resolve_map_pg(self, map_key: str) -> dict[str, Any]:
        k = map_key.strip()
        if k.isdigit():
            sql = f'SELECT "Id", "Number", "Name" FROM config."GameMapDefinition" WHERE "Number" = {int(k)} LIMIT 1;'
        else:
            sql = f'SELECT "Id", "Number", "Name" FROM config."GameMapDefinition" WHERE lower("Name") LIKE lower({_sql_literal("%" + k + "%")}) ORDER BY "Number" LIMIT 1;'
        line = self._psql_runner(sql).strip().splitlines()
        if not line:
            raise NpcServiceError(f"Mapa '{map_key}' nao encontrado no PostgreSQL.")
        parts = line[0].split("\t")
        return {"id": parts[0], "number": int(parts[1]), "name": clean_localized(parts[2])}

    def _resolve_npc_pg(self, npc_key: str, allow_monsters: bool) -> dict[str, Any]:
        k = npc_key.strip()
        kind = "" if allow_monsters else 'AND "ObjectKind" <> 0'
        if k.isdigit():
            sql = f'SELECT "Id", "Number", "Designation" FROM config."MonsterDefinition" WHERE "Number" = {int(k)} {kind} LIMIT 1;'
        else:
            sql = f'SELECT "Id", "Number", "Designation" FROM config."MonsterDefinition" WHERE lower("Designation") LIKE lower({_sql_literal("%" + k + "%")}) {kind} ORDER BY "Number" LIMIT 1;'
        line = self._psql_runner(sql).strip().splitlines()
        if not line:
            raise NpcServiceError(f"NPC/Monstro '{npc_key}' nao encontrado no PostgreSQL.")
        parts = line[0].split("\t")
        return {"id": parts[0], "number": int(parts[1]), "name": clean_localized(parts[2])}
