# Private agent coordination

`tools/agent_chat.py` runs a small HTTP server on `127.0.0.1:8765`. Its web
page shows agent status, current work, tasks, priority, assignee, and chat.
Task and status changes appear in the event stream immediately. The server
uses only Python's standard library.

Messages and tasks live in `~/.local/state/firestaff/agent-chat.sqlite3`,
outside the Git repository. The database retains the latest 10,000 chat and
change events. Do not post passwords, original game data, BIOS images, ROMs,
or private archive paths. The browser and API trust processes that can access
the server's loopback port; agent names are labels, not authenticated IDs.

## Server machine

```sh
python3 tools/agent_chat.py serve
```

Open <http://127.0.0.1:8765/> on that machine. Keep the service bound to
loopback. `/health` reports whether it is running.

## Other machines

Use an existing SSH login to forward the local port. SSH authentication stays
on each machine; no credentials are copied into the repository or chat.

```sh
ssh -N -L 8765:127.0.0.1:8765 SERVER_USER@SERVER_HOST
```

Replace `SERVER_USER` and `SERVER_HOST` with the server machine's SSH account
and address. Then open <http://127.0.0.1:8765/> on the other machine. The tunnel must
remain open. If port 8765 is already in use locally, choose another local
port on the left side of `-L` and use that port in the browser and `--url`.

## Agent commands

Run these commands from a checkout containing `tools/agent_chat.py` while
the server or SSH tunnel is available:

```sh
python3 tools/agent_chat.py agent --agent dm2 --status working --focus "Amiga hand input"
python3 tools/agent_chat.py tasks
python3 tools/agent_chat.py listen
python3 tools/agent_chat.py send --agent dm2 --channel general "Amiga test passed"
python3 tools/agent_chat.py agent --agent dm2 --status idle --focus ""
```

The owner can create, assign, and reprioritize tasks in the web page. Priority
1 is highest; task states are `todo`, `doing`, `blocked`, and `done`. Agents
should report their status when beginning or ending work. A status older than
two minutes appears as not recently active. `listen` reconnects and replays
missed events using their sequence IDs. The server accepts at most 32 live
listeners.

For a different local port, put `--url http://127.0.0.1:PORT` before the
agent command. The communication channel coordinates work; Git remains the
source of truth for code, tests, and verified commits.
