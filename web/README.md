# Local Web UI

Optional local interface for ChameleonCache. The browser is a presentation layer only; cache policies, workload generation, replay, and statistics remain implemented in C++.

Files: `index.html`, `app.js`, and `style.css`. They are served by the program `cham_server` (`src/web/`), which keeps one cache in memory and runs every button of the page on it.

## Run

```bash
cmake -S . -B build
cmake --build build --target cham_server
./build/cham_server            # Windows: build\cham_server.exe
```

Open `http://127.0.0.1:8080`. Another port or folder: `cham_server 9000 path/to/web`.

## What the page does

| Page | Same as CLI |
| --- | --- |
| Create (capacity, policy, W, E) | `CREATE` |
| Change mode | `MODE` |
| GET / PUT / REMOVE / CLEAR | `GET` `PUT` `REMOVE` `CLEAR` |
| Run workload (Repeated Hot Set, Sequential Scan, Changing Hot Set) | `GENERATE` + `REPLAY` |
| Compare policies (bar chart of the hit rate) | `COMPARE` |

The live table shows the entries in the order of the active policy (the last row is the next victim, with the frequency for LFU), the hits / misses / evictions after each request, and for ADAPTIVE the active policy and the number of policy changes. Wrong input (empty or two-word key, bad numbers, no cache yet) is shown as a red message.

## Files of the C++ side

- `include/cham/web/web_app.hpp`, `src/web/web_app.cpp`: the commands and the JSON answers (tested in `tests/web/test_web_app.cpp`).
- `include/cham/web/http_server.hpp`, `src/web/http_server.cpp`: a very small HTTP server (one client at a time, 127.0.0.1 only, only the three page files can be read).
- `src/web/server_main.cpp`: `main` of `cham_server`.
