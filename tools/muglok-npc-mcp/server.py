#!/usr/bin/env python3
"""MCP (Model Context Protocol) stdio JSON-RPC 2.0 server for MuGlok NPC Builder."""

from __future__ import annotations

import json
import sys
from typing import Any

from npc_service import NpcBuilderService, NpcServiceError

PROTOCOL_VERSION = "2024-11-05"
SERVER_INFO = {"name": "muglok-npc-mcp", "version": "1.0.0"}

TOOLS: list[dict[str, Any]] = [
    {
        "name": "list_maps",
        "description": "Lista todos os mapas do servidor OpenMU com numero, nome e quantidade de NPCs.",
        "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False},
    },
    {
        "name": "list_npc_definitions",
        "description": "Busca definicoes de NPCs (ou monstros se only_npcs=false) por nome ou numero.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "search": {"type": "string", "description": "Parte do nome ou numero do NPC (ex: Hanzo, 251)."},
                "only_npcs": {"type": "boolean", "description": "Se true (padrao), retorna apenas NPCs.", "default": True},
            },
            "additionalProperties": False,
        },
    },
    {
        "name": "list_map_npcs",
        "description": "Lista os NPCs ja posicionados em um mapa com suas coordenadas X/Y e spawnId.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "map": {"type": "string", "description": "Nome ou numero do mapa (ex: Lorencia ou 0)."},
                "only_npcs": {"type": "boolean", "description": "Se true (padrao), lista apenas NPCs.", "default": True},
            },
            "required": ["map"],
            "additionalProperties": False,
        },
    },
    {
        "name": "create_npc_spawn",
        "description": "Cria um NPC em coordenadas exatas (mapa, x, y, direcao). Persiste no PostgreSQL e faz spawn ao vivo no OpenMU.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "map": {"type": "string", "description": "Nome ou numero do mapa (ex: Lorencia ou 0)."},
                "npc": {"type": "string", "description": "Nome ou numero do NPC (ex: Hanzo ou 251)."},
                "x": {"type": "integer", "minimum": 0, "maximum": 255, "description": "Coordenada X (0..255)."},
                "y": {"type": "integer", "minimum": 0, "maximum": 255, "description": "Coordenada Y (0..255)."},
                "direction": {"type": "string", "description": "Direcao (South, North, East, West, SouthWest, etc. ou 0..8).", "default": "South"},
                "quantity": {"type": "integer", "minimum": 1, "maximum": 50, "default": 1},
                "allow_monsters": {"type": "boolean", "default": False},
            },
            "required": ["map", "npc", "x", "y"],
            "additionalProperties": False,
        },
    },
    {
        "name": "move_npc_spawn",
        "description": "Move um NPC existente (pelo spawn_id) para novas coordenadas X/Y e direcao.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "spawn_id": {"type": "string", "description": "UUID do spawn retornado por create_npc_spawn ou list_map_npcs."},
                "x": {"type": "integer", "minimum": 0, "maximum": 255},
                "y": {"type": "integer", "minimum": 0, "maximum": 255},
                "direction": {"type": "string", "default": "South"},
            },
            "required": ["spawn_id", "x", "y"],
            "additionalProperties": False,
        },
    },
    {
        "name": "delete_npc_spawn",
        "description": "Remove um spawn de NPC pelo spawn_id no OpenMU e no PostgreSQL.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "spawn_id": {"type": "string", "description": "UUID do spawn a remover."},
            },
            "required": ["spawn_id"],
            "additionalProperties": False,
        },
    },
    {
        "name": "create_ancient_test_shops",
        "description": "Cria NPCs mercadores de teste vendendo todos os sets Ancient Full por 1 Zen (sets inteiros por NPC).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "map": {"type": "string", "description": "Mapa destino (padrao Lorencia).", "default": "Lorencia"},
                "coordinates": {
                    "type": "array",
                    "description": "Coordenadas base [{x, y}]; estende em X+2 automaticamente quando precisar de mais lojas.",
                    "items": {
                        "type": "object",
                        "properties": {
                            "x": {"type": "integer", "minimum": 0, "maximum": 255},
                            "y": {"type": "integer", "minimum": 0, "maximum": 255},
                        },
                        "required": ["x", "y"],
                        "additionalProperties": False,
                    },
                },
                "direction": {"type": "string", "default": "South"},
            },
            "additionalProperties": False,
        },
    },
    {
        "name": "delete_ancient_test_shops",
        "description": "Remove todos os NPCs mercadores Ancient Full 1-Zen e suas lojas.",
        "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False},
    },
]


def _dispatch_tool(service: NpcBuilderService, name: str, args: dict[str, Any]) -> dict[str, Any]:
    if name == "list_maps":
        return service.list_maps()
    if name == "list_npc_definitions":
        return service.list_npc_definitions(
            search=str(args.get("search", "")),
            only_npcs=bool(args.get("only_npcs", True)),
        )
    if name == "list_map_npcs":
        return service.list_map_npcs(
            map_key=str(args["map"]),
            only_npcs=bool(args.get("only_npcs", True)),
        )
    if name == "create_npc_spawn":
        return service.create_npc_spawn(
            map_key=str(args["map"]),
            npc_key=str(args["npc"]),
            x=int(args["x"]),
            y=int(args["y"]),
            direction=args.get("direction", "South"),
            quantity=int(args.get("quantity", 1)),
            allow_monsters=bool(args.get("allow_monsters", False)),
        )
    if name == "move_npc_spawn":
        return service.move_npc_spawn(
            spawn_id=str(args["spawn_id"]),
            x=int(args["x"]),
            y=int(args["y"]),
            direction=args.get("direction", "South"),
        )
    if name == "delete_npc_spawn":
        return service.delete_npc_spawn(spawn_id=str(args["spawn_id"]))
    if name == "create_ancient_test_shops":
        coords = args.get("coordinates")
        return service.create_ancient_test_shops(
            map_key=str(args.get("map", "Lorencia")),
            coordinates=coords if isinstance(coords, list) else None,
            direction=args.get("direction", "South"),
        )
    if name == "delete_ancient_test_shops":
        return service.delete_ancient_test_shops()
    raise KeyError(f"Tool desconhecida: {name}")


def handle_message(msg: dict[str, Any], service: NpcBuilderService) -> dict[str, Any] | None:
    msg_id = msg.get("id")
    method = msg.get("method", "")
    params = msg.get("params") or {}

    # Notifications (no id) require no response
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
        except (KeyError, ValueError, NpcServiceError) as err:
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
    service = NpcBuilderService()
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
