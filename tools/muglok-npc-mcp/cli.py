#!/usr/bin/env python3
"""Quick CLI wrapper for MuGlok NPC Builder MCP service."""

from __future__ import annotations

import argparse
import json

from npc_service import NpcBuilderService


def main() -> int:
    parser = argparse.ArgumentParser(description="MuGlok NPC Builder CLI")
    sub = parser.add_subparsers(dest="cmd", required=True)

    sub.add_parser("list-maps")

    p_defs = sub.add_parser("list-npcs")
    p_defs.add_argument("--search", default="")
    p_defs.add_argument("--include-monsters", action="store_true")

    p_map = sub.add_parser("map-spawns")
    p_map.add_argument("map")
    p_map.add_argument("--include-monsters", action="store_true")

    p_add = sub.add_parser("create")
    p_add.add_argument("map")
    p_add.add_argument("npc")
    p_add.add_argument("x", type=int)
    p_add.add_argument("y", type=int)
    p_add.add_argument("--direction", default="South")
    p_add.add_argument("--quantity", type=int, default=1)
    p_add.add_argument("--allow-monsters", action="store_true")

    p_mv = sub.add_parser("move")
    p_mv.add_argument("spawn_id")
    p_mv.add_argument("x", type=int)
    p_mv.add_argument("y", type=int)
    p_mv.add_argument("--direction", default="South")

    p_del = sub.add_parser("delete")
    p_del.add_argument("spawn_id")

    args = parser.parse_args()
    svc = NpcBuilderService()

    if args.cmd == "list-maps":
        res = svc.list_maps()
    elif args.cmd == "list-npcs":
        res = svc.list_npc_definitions(args.search, not args.include_monsters)
    elif args.cmd == "map-spawns":
        res = svc.list_map_npcs(args.map, not args.include_monsters)
    elif args.cmd == "create":
        res = svc.create_npc_spawn(args.map, args.npc, args.x, args.y, args.direction, args.quantity, args.allow_monsters)
    elif args.cmd == "move":
        res = svc.move_npc_spawn(args.spawn_id, args.x, args.y, args.direction)
    else:
        res = svc.delete_npc_spawn(args.spawn_id)

    print(json.dumps(res, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
