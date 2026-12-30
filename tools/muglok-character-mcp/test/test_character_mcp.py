"""Unit & stdio JSON-RPC tests for MuGlok Character Editor MCP."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import unittest

MCP_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if MCP_DIR not in sys.path:
    sys.path.insert(0, MCP_DIR)

from character_service import (
    CharacterEditorService,
    CharacterServiceError,
    clean_localized,
    validate_edit_patch,
)
from server import handle_message


class TestCharacterMcp(unittest.TestCase):
    def test_clean_localized(self) -> None:
        self.assertEqual(clean_localized("Dark Knight||de=Dunkelritter||@src=x"), "Dark Knight")
        self.assertEqual(clean_localized("Lorencia"), "Lorencia")
        self.assertEqual(clean_localized(None), "")

    def test_validate_edit_patch(self) -> None:
        validate_edit_patch({"level": 5000, "strength": 32767, "x": 125, "y": 130, "renameTo": "Hero01"})
        with self.assertRaises(ValueError):
            validate_edit_patch({"level": 0})
        with self.assertRaises(ValueError):
            validate_edit_patch({"strength": 70000})
        with self.assertRaises(ValueError):
            validate_edit_patch({"x": 300})
        with self.assertRaises(ValueError):
            validate_edit_patch({"renameTo": "bad name!"})
        with self.assertRaises(ValueError):
            validate_edit_patch({"renameTo": "TooLongName123"})

    def test_live_api_edit_add_remove_disconnect(self) -> None:
        calls: list[tuple[str, str, dict | None]] = []

        def fake_http(method: str, path: str, body: dict | None):
            calls.append((method, path, body))
            if method == "PUT":
                return 200, {"updated": True, "character": {"name": "Hero"}}
            if method == "POST" and path.endswith("/items"):
                return 200, {"added": True, "slot": 12}
            if method == "DELETE":
                return 200, {"deleted": True, "slot": 12}
            if method == "POST" and path.endswith("/disconnect"):
                return 200, {"disconnected": True}
            return 200, {"accounts": []}

        svc = CharacterEditorService(http_caller=fake_http)
        edited = svc.edit_character("Hero", level=400, level_up_points=500, character_status="GameMaster")
        self.assertTrue(edited["updated"])
        added = svc.add_item_to_character("Hero", group=8, number=1, level=15, luck=True, full_excellent=True)
        self.assertTrue(added["added"])
        removed = svc.remove_item_from_character("Hero", 12)
        self.assertTrue(removed["deleted"])
        dc = svc.disconnect_account("test0")
        self.assertTrue(dc["disconnected"])

        self.assertEqual([c[0] for c in calls], ["PUT", "POST", "DELETE", "POST"])
        self.assertEqual(calls[0][2]["levelUpPoints"], 500)
        self.assertEqual(calls[0][2]["characterStatus"], "GameMaster")
        self.assertTrue(calls[1][2]["fullExcellent"])

    def test_offline_read_fallback_and_write_guard(self) -> None:
        def offline_http(_m: str, _p: str, _b: dict | None):
            raise ConnectionError("offline")

        def fake_psql(sql: str) -> str:
            if 'FROM data."Account" a' in sql and "string_agg" in sql:
                return "acc-1\ttest0\ttest@example.com\t0\t10\t20\t30\tHero,Mage\n"
            return ""

        svc = CharacterEditorService(http_caller=offline_http, psql_runner=fake_psql)
        res = svc.list_accounts()
        self.assertEqual(res["source"], "postgres_offline")
        self.assertEqual(res["accounts"][0]["loginName"], "test0")
        self.assertEqual(res["accounts"][0]["characters"], ["Hero", "Mage"])

        with self.assertRaises(CharacterServiceError):
            svc.edit_character("Hero", level=100)

    def test_jsonrpc_handlers_and_stdio_subprocess(self) -> None:
        svc = CharacterEditorService(http_caller=lambda _m, _p, _b: (200, {"accounts": []}))
        init = handle_message({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}}, svc)
        assert init is not None
        self.assertEqual(init["result"]["serverInfo"]["name"], "muglok-character-mcp")

        tools = handle_message({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}}, svc)
        assert tools is not None
        names = [t["name"] for t in tools["result"]["tools"]]
        self.assertEqual(len(names), 9)
        for expected in (
            "list_accounts",
            "get_account_characters",
            "get_character",
            "edit_character",
            "add_item_to_character",
            "remove_item_from_character",
            "disconnect_account",
        ):
            self.assertIn(expected, names)

        proc = subprocess.run(
            [sys.executable, os.path.join(MCP_DIR, "server.py")],
            input='{"jsonrpc":"2.0","id":10,"method":"initialize","params":{}}\n{"jsonrpc":"2.0","id":11,"method":"tools/list","params":{}}\n',
            capture_output=True,
            text=True,
            timeout=10,
            check=True,
        )
        lines = [json.loads(line) for line in proc.stdout.strip().splitlines()]
        self.assertEqual(len(lines), 2)
        self.assertEqual(lines[0]["id"], 10)
        self.assertEqual(len(lines[1]["result"]["tools"]), 9)


if __name__ == "__main__":
    unittest.main()
