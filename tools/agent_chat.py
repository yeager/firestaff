#!/usr/bin/env python3
"""Private, localhost-only coordination chat for Firestaff agents.

Run the server on one machine and reach it from others through SSH local
forwarding. Messages are stored outside the repository in a SQLite database.
Only the Python standard library is required.
"""

from __future__ import annotations

import argparse
import http.client
import json
import re
import sqlite3
import sys
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path


MAX_BODY = 16384
MAX_TEXT = 8192
MAX_HISTORY = 10000
NAME = re.compile(r"[A-Za-z0-9][A-Za-z0-9._/-]{0,63}\Z")
TASK_STATES = {"todo", "doing", "blocked", "done"}
AGENT_STATES = {"working", "idle", "blocked", "offline"}
DEFAULT_DB = Path.home() / ".local/state/firestaff/agent-chat.sqlite3"


@contextmanager
def connect(db_path: Path):
    db = sqlite3.connect(db_path, timeout=5)
    db.execute("PRAGMA busy_timeout=5000")
    try:
        with db:
            yield db
    finally:
        db.close()


def initialize(db_path: Path) -> int:
    db_path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    with connect(db_path) as db:
        db.execute("PRAGMA journal_mode=WAL")
        db.execute(
            "CREATE TABLE IF NOT EXISTS messages ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "created TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')), "
            "agent TEXT NOT NULL, channel TEXT NOT NULL, text TEXT NOT NULL)"
        )
        db.execute(
            "CREATE TABLE IF NOT EXISTS tasks ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, "
            "details TEXT NOT NULL DEFAULT '', priority INTEGER NOT NULL, "
            "assignee TEXT NOT NULL DEFAULT '', status TEXT NOT NULL DEFAULT 'todo', "
            "created TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')), "
            "updated TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')))"
        )
        db.execute(
            "CREATE TABLE IF NOT EXISTS agents ("
            "agent TEXT PRIMARY KEY, focus TEXT NOT NULL DEFAULT '', "
            "status TEXT NOT NULL DEFAULT 'idle', "
            "updated TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')))"
        )
        row = db.execute("SELECT COALESCE(MAX(id), 0) FROM messages").fetchone()
    return int(row[0])


def read_messages(db_path: Path, after: int, limit: int = 100) -> list[dict]:
    with connect(db_path) as db:
        rows = db.execute(
            "SELECT id, created, agent, channel, text FROM messages "
            "WHERE id > ? ORDER BY id LIMIT ?", (after, limit)
        ).fetchall()
    return [dict(zip(("id", "created", "agent", "channel", "text"), row))
            for row in rows]


def read_recent_messages(db_path: Path, limit: int = 100) -> list[dict]:
    with connect(db_path) as db:
        rows = db.execute(
            "SELECT id, created, agent, channel, text FROM messages "
            "ORDER BY id DESC LIMIT ?", (limit,)
        ).fetchall()
    return [dict(zip(("id", "created", "agent", "channel", "text"), row))
            for row in reversed(rows)]


def read_tasks(db_path: Path) -> list[dict]:
    with connect(db_path) as db:
        rows = db.execute(
            "SELECT id, title, details, priority, assignee, status, created, updated "
            "FROM tasks ORDER BY CASE status WHEN 'done' THEN 1 ELSE 0 END, "
            "priority, id DESC"
        ).fetchall()
    return [dict(zip(("id", "title", "details", "priority", "assignee",
                      "status", "created", "updated"), row)) for row in rows]


def read_agents(db_path: Path) -> list[dict]:
    with connect(db_path) as db:
        rows = db.execute(
            "SELECT agent, focus, status, updated FROM agents ORDER BY agent"
        ).fetchall()
    return [dict(zip(("agent", "focus", "status", "updated"), row))
            for row in rows]


def store_message(db_path: Path, agent: str, channel: str, message: str) -> int:
    with connect(db_path) as db:
        cursor = db.execute(
            "INSERT INTO messages(agent, channel, text) VALUES (?, ?, ?)",
            (agent, channel, message)
        )
        message_id = int(cursor.lastrowid)
        db.execute(
            "DELETE FROM messages WHERE id <= "
            "(SELECT COALESCE(MAX(id),0) - ? FROM messages)",
            (MAX_HISTORY,)
        )
    return message_id


def valid_task_fields(value: dict, creating: bool) -> bool:
    if not isinstance(value, dict) or not value or any(
            key not in {"title", "details", "priority", "assignee", "status"}
            for key in value):
        return False
    title = value.get("title")
    details = value.get("details")
    assignee = value.get("assignee")
    priority = value.get("priority")
    status = value.get("status")
    return not (
        (creating and (not isinstance(title, str) or not title.strip())) or
        (title is not None and (not isinstance(title, str) or
                                not title.strip() or len(title) > 160)) or
        (details is not None and (not isinstance(details, str) or
                                  len(details) > 4000)) or
        (assignee is not None and (not isinstance(assignee, str) or
                                   (assignee != "" and not NAME.fullmatch(assignee)))) or
        (priority is not None and (type(priority) is not int or
                                   priority < 1 or priority > 5)) or
        (status is not None and (not isinstance(status, str) or
                                 status not in TASK_STATES))
    )


class ChatServer(ThreadingHTTPServer):
    def __init__(self, address: tuple[str, int], db_path: Path):
        if address[0] != "127.0.0.1":
            raise ValueError("agent chat must bind to loopback")
        self.db_path = db_path
        self.last_id = initialize(db_path)
        self.changed = threading.Condition()
        self.subscribers = 0
        super().__init__(address, ChatHandler)


class ChatHandler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server: ChatServer

    def log_message(self, format: str, *args: object) -> None:
        # Request paths contain cursors only; never log message bodies.
        if self.path.split("?", 1)[0] == "/health":
            return
        super().log_message(format, *args)

    def host_allowed(self) -> bool:
        host = self.headers.get("Host", "").lower()
        port = self.server.server_port
        if host in ("127.0.0.1", f"127.0.0.1:{port}",
                    "localhost", f"localhost:{port}"):
            return True
        self.close_connection = True
        self.json_reply(403, {"error": "localhost Host required"})
        return False

    def json_reply(self, status: int, value: dict) -> None:
        body = json.dumps(value, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        if self.close_connection:
            self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(body)

    def read_json_body(self) -> dict | None:
        if self.headers.get_content_type() != "application/json":
            self.close_connection = True
            self.json_reply(415, {"error": "expected application/json"})
            return None
        try:
            size = int(self.headers.get("Content-Length", ""))
        except ValueError:
            self.close_connection = True
            self.json_reply(411, {"error": "Content-Length required"})
            return None
        if size < 1 or size > MAX_BODY:
            self.close_connection = True
            self.json_reply(413, {"error": "message too large"})
            return None
        try:
            value = json.loads(self.rfile.read(size))
        except (UnicodeDecodeError, json.JSONDecodeError):
            self.close_connection = True
            self.json_reply(400, {"error": "invalid JSON"})
            return None
        if not isinstance(value, dict):
            self.close_connection = True
            self.json_reply(400, {"error": "expected object"})
            return None
        return value

    def publish(self, agent: str, channel: str, message: str) -> int:
        message_id = store_message(self.server.db_path, agent, channel, message)
        with self.server.changed:
            self.server.last_id = max(self.server.last_id, message_id)
            self.server.changed.notify_all()
        return message_id

    def do_GET(self) -> None:
        if not self.host_allowed():
            return
        parsed = urllib.parse.urlsplit(self.path)
        if parsed.path == "/":
            body = (Path(__file__).with_name("agent_chat_dashboard.html")
                    .read_bytes())
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Security-Policy",
                             "default-src 'self'; script-src 'self' 'unsafe-inline'; "
                             "style-src 'self' 'unsafe-inline'; connect-src 'self'")
            self.end_headers()
            self.wfile.write(body)
            return
        if parsed.path == "/health":
            self.json_reply(200, {"ok": True})
            return
        if parsed.path == "/api/tasks":
            self.json_reply(200, {"tasks": read_tasks(self.server.db_path)})
            return
        if parsed.path == "/api/agents":
            self.json_reply(200, {"agents": read_agents(self.server.db_path)})
            return
        if parsed.path not in ("/events", "/messages"):
            self.json_reply(404, {"error": "not found"})
            return
        params = urllib.parse.parse_qs(parsed.query)
        raw_after = self.headers.get("Last-Event-ID") if parsed.path == "/events" else None
        if raw_after is None:
            raw_after = params.get("after", ["0"])[0]
        try:
            after = int(raw_after)
        except (TypeError, ValueError):
            self.json_reply(400, {"error": "invalid cursor"})
            return
        if after < 0 or after > 2**63 - 1:
            self.json_reply(400, {"error": "invalid cursor"})
            return
        if parsed.path == "/messages":
            messages = (read_recent_messages(self.server.db_path)
                        if after == 0 else read_messages(self.server.db_path, after))
            self.json_reply(200, {"messages": messages})
            return
        with self.server.changed:
            full = self.server.subscribers >= 32
            if not full:
                self.server.subscribers += 1
        if full:
            self.json_reply(503, {"error": "too many listeners"})
            return
        try:
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream; charset=utf-8")
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Accel-Buffering", "no")
            self.send_header("Connection", "close")
            self.end_headers()
            while True:
                messages = read_messages(self.server.db_path, after)
                if messages:
                    for message in messages:
                        payload = json.dumps(message, ensure_ascii=False)
                        self.wfile.write(
                            f"id: {message['id']}\ndata: {payload}\n\n".encode("utf-8")
                        )
                        after = message["id"]
                    self.wfile.flush()
                    continue
                self.wfile.write(b": heartbeat\n\n")
                self.wfile.flush()
                with self.server.changed:
                    if self.server.last_id <= after:
                        self.server.changed.wait(timeout=15)
        except (BrokenPipeError, ConnectionResetError, OSError):
            pass
        finally:
            with self.server.changed:
                self.server.subscribers -= 1

    def do_POST(self) -> None:
        if not self.host_allowed():
            return
        if self.path not in ("/messages", "/api/tasks", "/api/agents"):
            self.json_reply(404, {"error": "not found"})
            return
        value = self.read_json_body()
        if value is None:
            return
        if self.path == "/messages":
            agent = value.get("agent")
            channel = value.get("channel", "general")
            message = value.get("text")
            if not (isinstance(agent, str) and NAME.fullmatch(agent) and
                    isinstance(channel, str) and NAME.fullmatch(channel) and
                    isinstance(message, str) and message.strip() and
                    len(message.encode("utf-8")) <= MAX_TEXT):
                self.json_reply(400, {"error": "invalid message fields"})
                return
            self.json_reply(201, {"id": self.publish(agent, channel, message)})
            return
        if self.path == "/api/tasks":
            if not valid_task_fields(value, True):
                self.json_reply(400, {"error": "invalid task fields"})
                return
            with connect(self.server.db_path) as db:
                cursor = db.execute(
                    "INSERT INTO tasks(title, details, priority, assignee, status) "
                    "VALUES (?, ?, ?, ?, ?)",
                    (value["title"].strip(), value.get("details", ""),
                     value.get("priority", 3), value.get("assignee", ""),
                     value.get("status", "todo"))
                )
                task_id = int(cursor.lastrowid)
            self.publish("owner", "tasks", f"Task #{task_id} created: {value['title'].strip()}")
            self.json_reply(201, {"id": task_id})
            return
        agent = value.get("agent")
        focus = value.get("focus", "")
        status = value.get("status", "working")
        if (not isinstance(agent, str) or not NAME.fullmatch(agent) or
                not isinstance(focus, str) or len(focus) > 400 or
                not isinstance(status, str) or status not in AGENT_STATES):
            self.json_reply(400, {"error": "invalid message fields"})
            return
        with connect(self.server.db_path) as db:
            db.execute(
                "INSERT INTO agents(agent, focus, status) VALUES (?, ?, ?) "
                "ON CONFLICT(agent) DO UPDATE SET focus=excluded.focus, "
                "status=excluded.status, "
                "updated=strftime('%Y-%m-%dT%H:%M:%fZ','now')",
                (agent, focus, status)
            )
        self.publish(agent, "agents", f"{status}: {focus}".strip())
        self.json_reply(200, {"ok": True})

    def do_PATCH(self) -> None:
        if not self.host_allowed():
            return
        match = re.fullmatch(r"/api/tasks/([1-9][0-9]*)", self.path)
        if not match:
            self.json_reply(404, {"error": "not found"})
            return
        value = self.read_json_body()
        if value is None:
            return
        if not valid_task_fields(value, False):
            self.json_reply(400, {"error": "invalid task fields"})
            return
        task_id = int(match.group(1))
        fields = {key: item.strip() if key == "title" else item
                  for key, item in value.items()}
        assignments = ", ".join(f"{key}=?" for key in fields)
        parameters = list(fields.values()) + [task_id]
        with connect(self.server.db_path) as db:
            cursor = db.execute(
                f"UPDATE tasks SET {assignments}, "
                "updated=strftime('%Y-%m-%dT%H:%M:%fZ','now') WHERE id=?",
                parameters
            )
            if cursor.rowcount == 0:
                self.json_reply(404, {"error": "task not found"})
                return
        self.publish("owner", "tasks", f"Task #{task_id} updated: " +
                     ", ".join(f"{key}={item}" for key, item in fields.items()))
        self.json_reply(200, {"ok": True})


def api_json(base: str, path: str, value: dict | None = None,
             method: str | None = None) -> dict:
    body = None if value is None else json.dumps(value, ensure_ascii=False).encode("utf-8")
    request = urllib.request.Request(
        base.rstrip("/") + path, data=body,
        headers={"Content-Type": "application/json"} if body is not None else {},
        method=method,
    )
    with urllib.request.urlopen(request, timeout=20) as response:
        return json.load(response)


def listen(base: str, after: int) -> None:
    while True:
        request = urllib.request.Request(
            base.rstrip("/") + "/events?after=" + str(after),
            headers={"Accept": "text/event-stream", "Last-Event-ID": str(after)},
        )
        try:
            with urllib.request.urlopen(request, timeout=40) as response:
                for raw in response:
                    line = raw.decode("utf-8").strip()
                    if not line.startswith("data: "):
                        continue
                    message = json.loads(line[6:])
                    after = max(after, int(message["id"]))
                    print(f"#{after} [{message['channel']}] "
                          f"{message['agent']}: {message['text']}", flush=True)
        except (urllib.error.URLError, TimeoutError, http.client.RemoteDisconnected):
            time.sleep(1)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default="http://127.0.0.1:8765")
    commands = parser.add_subparsers(dest="command", required=True)
    serve = commands.add_parser("serve", help="serve on localhost")
    serve.add_argument("--port", type=int, default=8765)
    serve.add_argument("--db", type=Path, default=DEFAULT_DB)
    send = commands.add_parser("send", help="post a message")
    send.add_argument("--agent", required=True)
    send.add_argument("--channel", default="general")
    send.add_argument("text", nargs="?")
    follow = commands.add_parser("listen", help="stream and replay messages")
    follow.add_argument("--after", type=int, default=0)
    history = commands.add_parser("history", help="read recent messages")
    history.add_argument("--after", type=int, default=0)
    agent = commands.add_parser("agent", help="report current work")
    agent.add_argument("--agent", required=True)
    agent.add_argument("--status", choices=sorted(AGENT_STATES), default="working")
    agent.add_argument("--focus", default="")
    commands.add_parser("tasks", help="list current assignments")
    task_add = commands.add_parser("task-add", help="create a task")
    task_add.add_argument("title")
    task_add.add_argument("--details", default="")
    task_add.add_argument("--priority", type=int, choices=range(1, 6), default=3)
    task_add.add_argument("--assignee", default="")
    task_set = commands.add_parser("task-set", help="update a task")
    task_set.add_argument("id", type=int)
    task_set.add_argument("--priority", type=int, choices=range(1, 6))
    task_set.add_argument("--assignee")
    task_set.add_argument("--status", choices=sorted(TASK_STATES))
    args = parser.parse_args(argv)
    if args.command == "serve":
        with ChatServer(("127.0.0.1", args.port), args.db) as server:
            print(f"Firestaff agent chat listening on 127.0.0.1:{server.server_port}",
                  flush=True)
            try:
                server.serve_forever(poll_interval=0.2)
            except KeyboardInterrupt:
                pass
        return 0
    if args.command == "send":
        message = args.text if args.text is not None else sys.stdin.read()
        result = api_json(args.url, "/messages", {
            "agent": args.agent, "channel": args.channel, "text": message,
        })
        print(result["id"])
        return 0
    if args.command == "history":
        for message in api_json(args.url, f"/messages?after={args.after}")["messages"]:
            print(f"#{message['id']} [{message['channel']}] "
                  f"{message['agent']}: {message['text']}")
        return 0
    if args.command == "agent":
        api_json(args.url, "/api/agents", {
            "agent": args.agent, "status": args.status, "focus": args.focus,
        })
        return 0
    if args.command == "tasks":
        for task in api_json(args.url, "/api/tasks")["tasks"]:
            print(f"#{task['id']} P{task['priority']} [{task['status']}] "
                  f"{task['assignee'] or '-'}: {task['title']}")
        return 0
    if args.command == "task-add":
        result = api_json(args.url, "/api/tasks", {
            "title": args.title, "details": args.details,
            "priority": args.priority, "assignee": args.assignee,
        })
        print(result["id"])
        return 0
    if args.command == "task-set":
        changes = {key: item for key, item in {
            "priority": args.priority, "assignee": args.assignee,
            "status": args.status,
        }.items() if item is not None}
        if not changes:
            parser.error("task-set requires a field to change")
        api_json(args.url, f"/api/tasks/{args.id}", changes, method="PATCH")
        return 0
    listen(args.url, args.after)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
