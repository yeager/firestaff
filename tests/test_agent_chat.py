#!/usr/bin/env python3
"""Local concurrency and replay checks for tools/agent_chat.py."""

import importlib.util
import json
import os
import tempfile
import threading
import unittest
import urllib.error
import urllib.request
from pathlib import Path


MODULE_PATH = Path(__file__).resolve().parents[1] / "tools/agent_chat.py"
SPEC = importlib.util.spec_from_file_location("firestaff_agent_chat", MODULE_PATH)
CHAT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHAT)


class AgentChatTest(unittest.TestCase):
    def setUp(self):
        scratch_root = Path(os.environ.get("FIRESTAFF_AGENT_CHAT_TEST_DIR",
                                           "/dev/shm"))
        scratch_root.mkdir(parents=True, exist_ok=True)
        self.scratch = tempfile.TemporaryDirectory(prefix="firestaff-chat-",
                                                    dir=scratch_root)
        self.db_path = Path(self.scratch.name) / "chat.sqlite3"
        self.server = CHAT.ChatServer(("127.0.0.1", 0), self.db_path)
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        self.base = f"http://127.0.0.1:{self.server.server_port}"

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.thread.join(timeout=3)
        self.scratch.cleanup()

    def event(self, response):
        while True:
            line = response.readline()
            self.assertTrue(line, "event stream closed")
            if line.startswith(b"data: "):
                return json.loads(line[6:])

    def post(self, value):
        body = json.dumps(value).encode()
        request = urllib.request.Request(
            self.base + "/messages", data=body,
            headers={"Content-Type": "application/json"},
        )
        return urllib.request.urlopen(request, timeout=3)

    def test_two_subscribers_replay_and_rejection(self):
        self.assertEqual(CHAT.api_json(self.base, "/health"), {"ok": True})
        first = urllib.request.urlopen(self.base + "/events?after=0", timeout=3)
        second = urllib.request.urlopen(self.base + "/events?after=0", timeout=3)
        try:
            with self.post({"agent": "dm2", "channel": "main", "text": "ready"}) as reply:
                self.assertEqual(reply.status, 201)
                message_id = json.load(reply)["id"]
            self.assertEqual(self.event(first)["id"], message_id)
            self.assertEqual(self.event(second)["text"], "ready")
            with self.post({"agent": "csb", "channel": "main", "text": "received"}):
                pass
            self.assertEqual(self.event(first)["agent"], "csb")
            self.assertEqual(self.event(second)["agent"], "csb")
        finally:
            first.close()
            second.close()
        history = CHAT.api_json(self.base, f"/messages?after={message_id}")
        self.assertEqual([item["text"] for item in history["messages"]], ["received"])
        replay = urllib.request.urlopen(
            urllib.request.Request(self.base + "/events",
                                   headers={"Last-Event-ID": str(message_id)}),
            timeout=3,
        )
        try:
            self.assertEqual(self.event(replay)["text"], "received")
        finally:
            replay.close()
        with self.assertRaises(urllib.error.HTTPError) as invalid:
            self.post({"agent": "bad name", "text": "x"})
        self.assertEqual(invalid.exception.code, 400)
        invalid.exception.close()
        with self.assertRaises(urllib.error.HTTPError) as large:
            self.post({"agent": "dm2", "text": "x" * (CHAT.MAX_BODY + 1)})
        self.assertEqual(large.exception.code, 413)
        large.exception.close()
        self.assertEqual(len(CHAT.read_messages(self.db_path, 0)), 2)

    def test_non_loopback_bind_rejected(self):
        with self.assertRaises(ValueError):
            CHAT.ChatServer(("0.0.0.0", 0), self.db_path)
        request = urllib.request.Request(
            self.base + "/health", headers={"Host": "other.example"},
        )
        with self.assertRaises(urllib.error.HTTPError) as forbidden:
            urllib.request.urlopen(request, timeout=3)
        self.assertEqual(forbidden.exception.code, 403)
        forbidden.exception.close()

    def test_recent_history_and_oversize_connection_close(self):
        for index in range(105):
            CHAT.store_message(self.db_path, "dm2", "general", str(index))
        history = CHAT.api_json(self.base, "/messages?after=0")["messages"]
        self.assertEqual(len(history), 100)
        self.assertEqual((history[0]["text"], history[-1]["text"]),
                         ("5", "104"))
        request = urllib.request.Request(
            self.base + "/messages", data=b"x" * (CHAT.MAX_BODY + 1),
            headers={"Content-Type": "application/json"},
        )
        with self.assertRaises(urllib.error.HTTPError) as rejected:
            urllib.request.urlopen(request, timeout=3)
        self.assertEqual(rejected.exception.code, 413)
        self.assertEqual(rejected.exception.headers["Connection"], "close")
        rejected.exception.close()

    def test_dashboard_assignment_and_agent_status(self):
        with urllib.request.urlopen(self.base + "/", timeout=3) as page:
            self.assertEqual(page.status, 200)
            self.assertIn(b"agentsamordning", page.read())
        stream = urllib.request.urlopen(self.base + "/events?after=0", timeout=3)
        try:
            task = CHAT.api_json(self.base, "/api/tasks", {
                "title": "DM2 hand", "details": "Verify retail input",
                "priority": 1, "assignee": "dm2",
            })
            self.assertEqual(self.event(stream)["channel"], "tasks")
            self.assertEqual(CHAT.api_json(self.base, "/api/tasks")["tasks"][0]
                             ["assignee"], "dm2")
            CHAT.api_json(self.base, f"/api/tasks/{task['id']}",
                          {"priority": 2, "assignee": "csb", "status": "doing"},
                          method="PATCH")
            self.assertEqual(self.event(stream)["channel"], "tasks")
            changed = CHAT.api_json(self.base, "/api/tasks")["tasks"][0]
            self.assertEqual((changed["priority"], changed["assignee"],
                              changed["status"]), (2, "csb", "doing"))
            CHAT.api_json(self.base, "/api/agents", {
                "agent": "csb", "status": "working", "focus": "HUD",
            })
            self.assertEqual(self.event(stream)["channel"], "agents")
            self.assertEqual(CHAT.api_json(self.base, "/api/agents")["agents"][0]
                             ["focus"], "HUD")
            with self.assertRaises(urllib.error.HTTPError) as invalid:
                CHAT.api_json(self.base, f"/api/tasks/{task['id']}",
                              {"priority": 0}, method="PATCH")
            self.assertEqual(invalid.exception.code, 400)
            invalid.exception.close()
        finally:
            stream.close()


if __name__ == "__main__":
    unittest.main()
