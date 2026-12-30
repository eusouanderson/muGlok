#!/usr/bin/env python3
"""Quick CLI wrapper for MuGlok Character Editor MCP service."""

from __future__ import annotations

import argparse
import json
import sys

from character_service import CharacterEditorService, CharacterServiceError


def main() -> int:
    parser = argparse.ArgumentParser(description="MuGlok Character Editor CLI")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_acc = sub.add_parser("list-accounts", help="Lista contas")
    p_acc.add_argument("--search", default="")
    p_acc.add_argument("--limit", type=int, default=50)

    p_ac = sub.add_parser("account", help="Lista personagens de uma conta")
    p_ac.add_argument("login_name")

    p_get = sub.add_parser("get", help="Detalha um personagem")
    p_get.add_argument("character_name")

    sub.add_parser("classes", help="Lista classes")

    p_items = sub.add_parser("items", help="Busca definicoes de itens")
    p_items.add_argument("--search", default="")
    p_items.add_argument("--group", type=int, default=None)
    p_items.add_argument("--limit", type=int, default=50)

    p_edit = sub.add_parser("edit", help="Edita atributos/status de um personagem")
    p_edit.add_argument("character_name")
    p_edit.add_argument("--level", type=int)
    p_edit.add_argument("--master-level", type=int)
    p_edit.add_argument("--resets", type=int)
    p_edit.add_argument("--level-up-points", type=int)
    p_edit.add_argument("--master-level-up-points", type=int)
    p_edit.add_argument("--strength", type=int)
    p_edit.add_argument("--agility", type=int)
    p_edit.add_argument("--vitality", type=int)
    p_edit.add_argument("--energy", type=int)
    p_edit.add_argument("--leadership", type=int)
    p_edit.add_argument("--money", type=int)
    p_edit.add_argument("--vault-money", type=int)
    p_edit.add_argument("--map")
    p_edit.add_argument("--x", type=int)
    p_edit.add_argument("--y", type=int)
    p_edit.add_argument("--class", dest="character_class")
    p_edit.add_argument("--status", dest="character_status")
    p_edit.add_argument("--state")
    p_edit.add_argument("--pk-count", dest="player_kill_count", type=int)
    p_edit.add_argument("--legacy-points", dest="legacy_available_points", type=int)
    p_edit.add_argument("--rename-to")
    p_edit.add_argument("--kick-if-online", action="store_true")

    p_add = sub.add_parser("add-item", help="Adiciona item ao personagem")
    p_add.add_argument("character_name")
    p_add.add_argument("--group", type=int)
    p_add.add_argument("--number", type=int)
    p_add.add_argument("--search", dest="item_search")
    p_add.add_argument("--level", type=int, default=0)
    p_add.add_argument("--luck", action="store_true")
    p_add.add_argument("--skill", action="store_true")
    p_add.add_argument("--option-level", type=int, default=0)
    p_add.add_argument("--full-excellent", action="store_true")
    p_add.add_argument("--ancient", action="store_true")
    p_add.add_argument("--to-vault", action="store_true")
    p_add.add_argument("--kick-if-online", action="store_true")

    p_rm = sub.add_parser("remove-item", help="Remove item de um slot")
    p_rm.add_argument("character_name")
    p_rm.add_argument("slot", type=int)
    p_rm.add_argument("--from-vault", action="store_true")
    p_rm.add_argument("--kick-if-online", action="store_true")

    p_dc = sub.add_parser("disconnect", help="Desconecta conta online")
    p_dc.add_argument("login_name")

    args = parser.parse_args()
    svc = CharacterEditorService()

    try:
        if args.cmd == "list-accounts":
            result = svc.list_accounts(search=args.search, limit=args.limit)
        elif args.cmd == "account":
            result = svc.get_account_characters(args.login_name)
        elif args.cmd == "get":
            result = svc.get_character(args.character_name)
        elif args.cmd == "classes":
            result = svc.list_character_classes()
        elif args.cmd == "items":
            result = svc.list_items(search=args.search, item_group=args.group, limit=args.limit)
        elif args.cmd == "edit":
            result = svc.edit_character(
                args.character_name,
                level=args.level,
                master_level=args.master_level,
                resets=args.resets,
                level_up_points=args.level_up_points,
                master_level_up_points=args.master_level_up_points,
                strength=args.strength,
                agility=args.agility,
                vitality=args.vitality,
                energy=args.energy,
                leadership=args.leadership,
                money=args.money,
                vault_money=args.vault_money,
                map=args.map,
                x=args.x,
                y=args.y,
                character_class=args.character_class,
                character_status=args.character_status,
                state=args.state,
                player_kill_count=args.player_kill_count,
                legacy_available_points=args.legacy_available_points,
                rename_to=args.rename_to,
                kick_if_online=args.kick_if_online,
            )
        elif args.cmd == "add-item":
            result = svc.add_item_to_character(
                args.character_name,
                group=args.group,
                number=args.number,
                item_search=args.item_search,
                level=args.level,
                luck=args.luck,
                skill=args.skill,
                option_level=args.option_level,
                full_excellent=args.full_excellent,
                ancient=args.ancient,
                to_vault=args.to_vault,
                kick_if_online=args.kick_if_online,
            )
        elif args.cmd == "remove-item":
            result = svc.remove_item_from_character(
                args.character_name,
                args.slot,
                from_vault=args.from_vault,
                kick_if_online=args.kick_if_online,
            )
        elif args.cmd == "disconnect":
            result = svc.disconnect_account(args.login_name)
        else:
            raise ValueError(f"Comando desconhecido: {args.cmd}")
    except (ValueError, CharacterServiceError) as err:
        print(json.dumps({"error": str(err)}, ensure_ascii=False, indent=2), file=sys.stderr)
        return 1

    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
