# B-Tree Visualizer – C++ Backend

Requires CMake ≥ 3.14, a C++17 compiler, and internet access on first configure (fetches cpp-httplib and nlohmann/json).

    cmake -S . -B build && cmake --build build -j
    ./build/btree_tests            # invariant tests (degrees 2-5, ascending/descending/random)
    ./build/btree_server 8080      # REST API on http://localhost:8080

## Endpoints (all JSON, CORS enabled)
| Method | Path | Body / query |
|---|---|---|
| POST | /api/tree/create | `{degree: 2..10, sessionId?}` → returns `sessionId` |
| POST | /api/tree/insert | `{sessionId, key}` → tree, events (with snapshots), stats, comparisons, executionTimeMicros; 409 on duplicate |
| POST | /api/tree/insert-batch | `{sessionId, keys[]}` (events only for ≤50 keys) |
| POST | /api/tree/search | `{sessionId, key}` → found, path, visitedNodes, comparisons |
| POST | /api/tree/reset | `{sessionId}` |
| GET | /api/tree/structure, /stats, /traverse | `?sessionId=` |
| GET | /api/database/students | student table + index tree |
| POST | /api/database/insert | `{studentId, name, department, semester}` |
| POST | /api/database/search | `{studentId}` → record, index path, index vs linear comparisons |

Event types: start, create, visit, warning, split, insert, rejected, done. `split` and `insert`/`start`/`done` events carry a `tree` snapshot so the frontend replays the real algorithm.
