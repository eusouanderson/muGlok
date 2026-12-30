"""Unit & stdio JSON-RPC tests for MuGlok NPC Builder MCP."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import unittest

MCP_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if MCP_DIR not in sys.path:
    sys.path.insert(0, MCP_DIR)

from npc_service import NpcBuilderService, clean_localized, parse_direction, validate_bounds
from server import handle_message


class TestNpcMcp(unittest.TestCase):
    def test_clean_localized(self) -> None:
        self.assertEqual(clean_localized("Hanzo||de=Hanzo||@src=x"), "Hanzo")
        self.assertEqual(clean_localized("Lorencia"), "Lorencia")
        self.assertEqual(clean_localized(None), "")

    def test_parse_direction(self) -> None:
        self.assertEqual(parse_direction("South"), (3, "South"))
        self.assertEqual(parse_direction("sul"), (3, "South"))
        self.assertEqual(parse_direction("1"), (1, "West"))
        self.assertEqual(parse_direction(""), (3, "South"))
        with self.assertRaises(ValueError):
            parse_direction("nowhere")

    def test_validate_bounds(self) -> None:
        validate_bounds(0, 255, 1)
        validate_bounds(135, 128, 50)
        with self.assertRaises(ValueError):
            validate_bounds(-1, 10)
        with self.assertRaises(ValueError):
            validate_bounds(10, 256)
        with self.assertRaises(ValueError):
            validate_bounds(10, 10, 0)

    def test_live_api_create_move_delete(self) -> None:
        calls: list[tuple[str, str]] = []

        def fake_http(method: str, path: str, body: dict | None):
            calls.append((method, path))
            if method == "POST":
                return 201, {"spawnId": "11111111-1111-1111-1111-111111111111", "liveSpawned": True, **body}
            if method == "PUT":
                return 200, {"spawnId": path.rsplit("/", 1)[-1], "liveUpdated": True, **body}
            if method == "DELETE":
                return 200, {"deleted": True}
            return 200, {"maps": []}

        svc = NpcBuilderService(http_caller=fake_http)
        created = svc.create_npc_spawn("Lorencia", "251", 135, 128, "South")
        self.assertTrue(created["liveSpawned"])
        self.assertEqual(created["source"], "live_api")

        moved = svc.move_npc_spawn(created["spawnId"], 140, 130, "North")
        self.assertTrue(moved["liveUpdated"])

        deleted = svc.delete_npc_spawn(created["spawnId"])
        self.assertTrue(deleted["deleted"])
        self.assertEqual([m for m, _ in calls], ["POST", "PUT", "DELETE"])

    def test_postgres_offline_fallback(self) -> None:
        sql_log: list[str] = []

        def offline_http(_m: str, _p: str, _b: dict | None):
            raise ConnectionError("offline")

        def fake_psql(sql: str) -> str:
            sql_log.append(sql)
            if "GameMapDefinition" in sql:
                return "map-uuid\t0\tLorencia||de=Lorencia\n"
            if "MonsterDefinition" in sql:
                return "npc-uuid\t251\tHanzo||@src=x\n"
            return ""

        svc = NpcBuilderService(http_caller=offline_http, psql_runner=fake_psql)
        res = svc.create_npc_spawn("Lorencia", "Hanzo", 130, 125, "West")
        self.assertFalse(res["liveSpawned"])
        self.assertEqual(res["source"], "postgres_offline")
        self.assertEqual(res["direction"], "West")
        self.assertTrue(any("INSERT INTO config.\"MonsterSpawnArea\"" in s for s in sql_log))

    def test_jsonrpc_handlers_and_stdio_subprocess(self) -> None:
        svc = NpcBuilderService(http_caller=lambda _m, _p, _b: (200, {"maps": [{"number": 0, "name": "Lorencia"}]}))
        init = handle_message({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}}, svc)
        assert init is not None
        self.assertEqual(init["result"]["serverInfo"]["name"], "muglok-npc-mcp")

        tools = handle_message({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}}, svc)
        assert tools is not None
        names = [t["name"] for t in tools["result"]["tools"]]
        self.assertIn("create_npc_spawn", names)
        self.assertIn("create_ancient_test_shops", names)
        self.assertIn("delete_ancient_test_shops", names)
        self.assertEqual(len(names), 8)

        calls: list[tuple[str, str]] = []

        def fake_ancient_http(method: str, path: str, body: dict | None):
            calls.append((method, path))
            return 200, {"ok": True, "path": path, "body": body}

        ancient_svc = NpcBuilderService(http_caller=fake_ancient_http)
        created_shops = ancient_svc.create_ancient_test_shops("Lorencia", [{"x": 141, "y": 135}], "South")
        self.assertTrue(created_shops["ok"])
        deleted_shops = ancient_svc.delete_ancient_test_shops()
        self.assertTrue(deleted_shops["ok"])
        self.assertEqual(calls, [("POST", "/ancient-test-shops"), ("DELETE", "/ancient-test-shops")])

        proc = subprocess.run(
            [sys.executable, os.path.join(MCP_DIR, "server.py")],
            input='{"jsonrpc":"2.0","id":10,"method":"initialize","params":{}}\n{"jsonrpc":"2.0","id":11,"method":"tools/list","params":{}}\n',
            capture_output=True,
            text=True,
            timeout=10,
            check=True,
        )
        lines = [json.loads(l) for l in proc.stdout.strip().splitlines()]
        self.assertEqual(len(lines), 2)
        self.assertEqual(lines[0]["id"], 10)
        self.assertEqual(lines[1]["id"], 11)


if __name__ == "__main__":
    unittest.main()
