#!/usr/bin/env python3
"""MCP (Model Context Protocol) stdio JSON-RPC 2.0 server for MuGlok Character Editor."""

from __future__ import annotations

import json
import sys
from typing import Any

from character_service import CharacterEditorService, CharacterServiceError

PROTOCOL_VERSION = "2024-11-05"
SERVER_INFO = {"name": "muglok-character-mcp", "version": "1.0.0"}

TOOLS: list[dict[str, Any]] = [
    {
        "name": "list_accounts",
        "description": "Lista contas do servidor OpenMU (sem expor senhas/hashes), com status online e nomes dos personagens.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "search": {"type": "string", "description": "Filtro opcional por login, email ou personagem.", "default": ""},
                "limit": {"type": "integer", "minimum": 1, "maximum": 100, "default": 50},
            },
            "additionalProperties": False,
        },
    },
    {
        "name": "get_account_characters",
        "description": "Lista todos os personagens de uma conta especifica com classe, nivel, stats, zen, mapa e status.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "login_name": {"type": "string", "description": "Login exato da conta."},
            },
            "required": ["login_name"],
            "additionalProperties": False,
        },
    },
    {
        "name": "get_character",
        "description": "Retorna ficha completa de um personagem (stats, pontos, XP, Zen/Bau, Arvore do Legado, skills, inventario e bau).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "character_name": {"type": "string", "description": "Nome exato do personagem."},
            },
            "required": ["character_name"],
            "additionalProperties": False,
        },
    },
    {
        "name": "list_character_classes",
        "description": "Lista todas as classes de personagem disponiveis no servidor (numero, nome, master).",
        "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False},
    },
    {
        "name": "list_items",
        "description": "Busca definicoes de itens por nome, grupo ou numero para uso com add_item_to_character.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "search": {"type": "string", "default": ""},
                "item_group": {"type": "integer", "minimum": 0, "maximum": 15},
                "limit": {"type": "integer", "minimum": 1, "maximum": 200, "default": 50},
            },
            "additionalProperties": False,
        },
    },
    {
        "name": "edit_character",
        "description": "Edita personagem offline (ou desconecta se kick_if_online=true) com reserva exclusiva do LoginServer: level, stats, pontos, zen, mapa/coords, classe, GM/status, PK, pontos da Arvore do Legado e renomear.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "character_name": {"type": "string", "description": "Nome atual do personagem."},
                "level": {"type": "integer", "minimum": 1, "maximum": 16000000},
                "master_level": {"type": "integer", "minimum": 0, "maximum": 1000},
                "resets": {"type": "integer", "minimum": 0, "maximum": 1000000},
                "experience": {"type": "integer", "minimum": 0},
                "master_experience": {"type": "integer", "minimum": 0},
                "level_up_points": {"type": "integer", "minimum": 0, "maximum": 10000000},
                "master_level_up_points": {"type": "integer", "minimum": 0, "maximum": 10000000},
                "strength": {"type": "integer", "minimum": 0, "maximum": 65535},
                "agility": {"type": "integer", "minimum": 0, "maximum": 65535},
                "vitality": {"type": "integer", "minimum": 0, "maximum": 65535},
                "energy": {"type": "integer", "minimum": 0, "maximum": 65535},
                "leadership": {"type": "integer", "minimum": 0, "maximum": 65535},
                "money": {"type": "integer", "minimum": 0},
                "vault_money": {"type": "integer", "minimum": 0},
                "map": {"type": "string", "description": "Nome ou numero do mapa (ex: Lorencia ou 0)."},
                "x": {"type": "integer", "minimum": 0, "maximum": 255},
                "y": {"type": "integer", "minimum": 0, "maximum": 255},
                "character_class": {"type": "string", "description": "Numero ou nome da classe."},
                "character_status": {"type": "string", "description": "Normal, Banned ou GameMaster."},
                "state": {"type": "string", "description": "HeroState (Normal, Hero, LightHero, etc.)."},
                "player_kill_count": {"type": "integer", "minimum": 0, "maximum": 1000},
                "legacy_available_points": {"type": "integer", "minimum": 0, "maximum": 65535},
                "rename_to": {"type": "string", "description": "Novo nome unico (1..10 ASCII sem espacos)."},
                "kick_if_online": {"type": "boolean", "default": False},
            },
            "required": ["character_name"],
            "additionalProperties": False,
        },
    },
    {
        "name": "add_item_to_character",
        "description": "Adiciona um item (opcionalmente +15, Luck, Skill, +16 opt, Full Excellent e/ou Ancient) no inventario ou bau do personagem.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "character_name": {"type": "string"},
                "group": {"type": "integer", "minimum": 0, "maximum": 15},
                "number": {"type": "integer", "minimum": 0, "maximum": 511},
                "item_search": {"type": "string", "description": "Nome do item quando group/number nao forem informados."},
                "level": {"type": "integer", "minimum": 0, "maximum": 15, "default": 0},
                "luck": {"type": "boolean", "default": False},
                "skill": {"type": "boolean", "default": False},
                "option_level": {"type": "integer", "minimum": 0, "maximum": 4, "default": 0},
                "full_excellent": {"type": "boolean", "default": False},
                "ancient": {"type": "boolean", "default": False},
                "to_vault": {"type": "boolean", "default": False},
                "kick_if_online": {"type": "boolean", "default": False},
            },
            "required": ["character_name"],
            "additionalProperties": False,
        },
    },
    {
        "name": "remove_item_from_character",
        "description": "Remove um item de um slot especifico do inventario ou bau do personagem.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "character_name": {"type": "string"},
                "slot": {"type": "integer", "minimum": 0, "maximum": 255},
                "from_vault": {"type": "boolean", "default": False},
                "kick_if_online": {"type": "boolean", "default": False},
            },
            "required": ["character_name", "slot"],
            "additionalProperties": False,
        },
    },
    {
        "name": "disconnect_account",
        "description": "Desconecta uma conta online do servidor de jogo.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "login_name": {"type": "string"},
            },
            "required": ["login_name"],
            "additionalProperties": False,
        },
    },
]


def _dispatch_tool(service: CharacterEditorService, name: str, args: dict[str, Any]) -> dict[str, Any]:
    if name == "list_accounts":
        return service.list_accounts(
            search=str(args.get("search", "")),
            limit=int(args.get("limit", 50)),
        )
    if name == "get_account_characters":
        return service.get_account_characters(login_name=str(args["login_name"]))
    if name == "get_character":
        return service.get_character(character_name=str(args["character_name"]))
    if name == "list_character_classes":
        return service.list_character_classes()
    if name == "list_items":
        ig = args.get("item_group")
        return service.list_items(
            search=str(args.get("search", "")),
            item_group=int(ig) if ig is not None else None,
            limit=int(args.get("limit", 50)),
        )
    if name == "edit_character":
        fields = {k: v for k, v in args.items() if k != "character_name"}
        return service.edit_character(character_name=str(args["character_name"]), **fields)
    if name == "add_item_to_character":
        return service.add_item_to_character(
            character_name=str(args["character_name"]),
            group=int(args["group"]) if args.get("group") is not None else None,
            number=int(args["number"]) if args.get("number") is not None else None,
            item_search=args.get("item_search"),
            level=int(args.get("level", 0)),
            luck=bool(args.get("luck", False)),
            skill=bool(args.get("skill", False)),
            option_level=int(args.get("option_level", 0)),
            full_excellent=bool(args.get("full_excellent", False)),
            ancient=bool(args.get("ancient", False)),
            to_vault=bool(args.get("to_vault", False)),
            kick_if_online=bool(args.get("kick_if_online", False)),
        )
    if name == "remove_item_from_character":
        return service.remove_item_from_character(
            character_name=str(args["character_name"]),
            slot=int(args["slot"]),
            from_vault=bool(args.get("from_vault", False)),
            kick_if_online=bool(args.get("kick_if_online", False)),
        )
    if name == "disconnect_account":
        return service.disconnect_account(login_name=str(args["login_name"]))
    raise KeyError(f"Tool desconhecida: {name}")


def handle_message(msg: dict[str, Any], service: CharacterEditorService) -> dict[str, Any] | None:
    msg_id = msg.get("id")
    method = msg.get("method", "")
    params = msg.get("params") or {}

    if msg_id is None:
        return None

    if method == "initialize":
        return {
            "jsonrpc": "2.0",
            "id": msg_id,
            "result": {
                "protocolVersion": PROTOCOL_VERSION,
                "capabilities": {"tools": {}},
                "serverInfo": SERVER_INFO,
            },
        }
    if method == "ping":
        return {"jsonrpc": "2.0", "id": msg_id, "result": {}}
    if method == "tools/list":
        return {"jsonrpc": "2.0", "id": msg_id, "result": {"tools": TOOLS}}
    if method == "tools/call":
        tool_name = str(params.get("name", ""))
        arguments = params.get("arguments") or {}
        try:
            data = _dispatch_tool(service, tool_name, arguments)
            return {
                "jsonrpc": "2.0",
                "id": msg_id,
                "result": {
                    "content": [{"type": "text", "text": json.dumps(data, ensure_ascii=False, indent=2)}],
                    "isError": False,
                },
            }
        except (KeyError, ValueError, CharacterServiceError) as err:
            return {
                "jsonrpc": "2.0",
                "id": msg_id,
                "result": {
                    "content": [{"type": "text", "text": json.dumps({"error": str(err)}, ensure_ascii=False)}],
                    "isError": True,
                },
            }

    return {
        "jsonrpc": "2.0",
        "id": msg_id,
        "error": {"code": -32601, "message": f"Method not found: {method}"},
    }


def main() -> int:
    service = CharacterEditorService()
    for line in sys.stdin:
        text = line.strip()
        if not text:
            continue
        try:
            msg = json.loads(text)
        except json.JSONDecodeError as err:
            err_resp = {
                "jsonrpc": "2.0",
                "id": None,
                "error": {"code": -32700, "message": f"Parse error: {err}"},
            }
            sys.stdout.write(json.dumps(err_resp) + "\n")
            sys.stdout.flush()
            continue

        resp = handle_message(msg, service)
        if resp is not None:
            sys.stdout.write(json.dumps(resp, ensure_ascii=False) + "\n")
            sys.stdout.flush()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
