<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./assets/liftoff-hero-dark.svg">
  <img alt="Tree009 — Interactive B-Tree Visualizer" src="./assets/liftoff-hero-light.svg" width="100%">
</picture>
</p>

<h1 align="center">Tree009 — Interactive B-Tree Visualizer</h1>

<p align="center">
  A full-stack B-Tree visualization and database indexing simulator with a <b>C++17 REST backend</b> and a <b>React + TypeScript + Vite</b> frontend.
</p>

<p align="center">
  <a href="#features">Features</a> ·
  <a href="#tech-stack">Tech Stack</a> ·
  <a href="#getting-started">Getting Started</a> ·
  <a href="#api-reference">API Reference</a> ·
  <a href="#project-structure">Project Structure</a> ·
  <a href="#testing">Testing</a>
</p>

---

## Features

- **Real C++17 B-Tree Engine** (`BTree`, `BTreeNode`) supporting configurable minimum degrees (`2` to `10`).
- **Step-by-Step Event Replay**: Insertion returns structured algorithm events (`start`, `create`, `visit`, `warning`, `split`, `insert`, `rejected`, `done`) with live `tree` snapshots so the UI replays real splits and updates.
- **Batch Insertion**: Insert multiple keys at once via `/api/tree/insert-batch` (event snapshots generated for batches of `<= 50` keys).
- **Search & Traversal**: Inspect visited nodes, search paths, comparison counts, and execution time in microseconds.
- **Database Index Simulator**: Manage student records (`studentId`, `name`, `department`, `semester`) backed by a B-Tree index and compare indexed lookup vs. linear scan comparisons.
- **Session Isolation**: Create and reset independent tree sessions using `sessionId`.
- **CORS-Enabled JSON API**: Powered by `cpp-httplib` and `nlohmann/json`.

---

## Tech Stack

| Layer | Technologies |
| --- | --- |
| **Backend** | C++17, CMake (`>= 3.14`), [`cpp-httplib`](https://github.com/yhirose/cpp-httplib) `v0.18.3`, [`nlohmann/json`](https://github.com/nlohmann/json) `v3.11.3` |
| **Frontend** | React 18, TypeScript 5, Vite 5, CSS |
| **Testing** | CTest / `btree_tests` invariant suite |

---

## Getting Started

<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./assets/liftoff-plan-dark.svg">
  <img alt="Clone, build, and run" src="./assets/liftoff-plan-light.svg" width="100%">
</picture>
</p>

### Prerequisites

- **CMake** `>= 3.14` and a **C++17** compiler (internet access required on first configure so CMake FetchContent can download `cpp-httplib` and `nlohmann/json`)
- **Node.js** and **npm**

### 1. Clone the repository

```bash
git clone https://github.com/Alok1300/Tree009.git
cd Tree009
```

### 2. Build and run the C++ backend

```bash
cmake -S . -B build && cmake --build build -j
./build/btree_server 8080
```

The backend REST API starts at `http://localhost:8080`.

> **Note on file layout:** `CMakeLists.txt` references `src/` and `include/` directories (`src/BTree.cpp`, `src/BTreeNode.cpp`, `src/main.cpp`, `src/Api.cpp`, `tests/test_btree.cpp`). If your local checkout stores those files at the repository root, ensure they match the expected layout or extract `btree-visualizer-full.zip` before building.

### 3. Start the frontend

```bash
npm install
npm run dev
```

Vite proxies `/api` requests to `http://localhost:8080` by default. You can override the backend URL with the `BTREE_API` environment variable:

```bash
BTREE_API=http://localhost:9000 npm run dev
```

To create a production build:

```bash
npm run build
npm run preview
```

---

## API Reference

All endpoints return JSON and have CORS enabled.

### Tree Operations

| Method | Endpoint | Description / Payload |
| --- | --- | --- |
| `POST` | `/api/tree/create` | Body: `{ "degree": 2..10, "sessionId"?: string }` → returns `sessionId` |
| `POST` | `/api/tree/insert` | Body: `{ "sessionId": string, "key": number }` → returns `tree`, `events`, `stats`, `comparisons`, `executionTimeMicros` (`409` on duplicate) |
| `POST` | `/api/tree/insert-batch` | Body: `{ "sessionId": string, "keys": number[] }` → returns updated tree (events included for `<= 50` keys) |
| `POST` | `/api/tree/search` | Body: `{ "sessionId": string, "key": number }` → returns `found`, `path`, `visitedNodes`, `comparisons` |
| `POST` | `/api/tree/reset` | Body: `{ "sessionId": string }` → resets the session tree |
| `GET` | `/api/tree/structure?sessionId=` | Returns the current tree structure |
| `GET` | `/api/tree/stats?sessionId=` | Returns tree statistics (node count, height, etc.) |
| `GET` | `/api/tree/traverse?sessionId=` | Returns in-order traversal of all keys |

### Student Database Index Operations

| Method | Endpoint | Description / Payload |
| --- | --- | --- |
| `GET` | `/api/database/students` | Returns the student table along with its B-Tree index |
| `POST` | `/api/database/insert` | Body: `{ "studentId", "name", "department", "semester" }` |
| `POST` | `/api/database/search` | Body: `{ "studentId" }` → returns record, index path, and index vs. linear scan comparisons |

### Event Types

`start` · `create` · `visit` · `warning` · `split` · `insert` · `rejected` · `done`

---

## Testing

Run the C++ B-Tree invariant tests (covers degrees `2–5` with ascending, descending, and random key sequences):

```bash
./build/btree_tests
```

---

## Project Structure

```text
Tree009/
├── Api.cpp / Api.h          # HTTP REST API handlers (cpp-httplib)
├── BTree.cpp / BTree.h      # Core B-Tree implementation
├── BTreeNode.cpp / .h       # B-Tree node structure and split logic
├── main.cpp                 # Backend server entry point
├── test_btree.cpp           # Invariant test suite
├── CMakeLists.txt           # CMake build and FetchContent config
├── App.tsx                  # Main React application
├── TreeView.tsx             # Tree rendering component
├── api.ts                   # Frontend API client
├── types.ts                 # Shared TypeScript interfaces
├── main.tsx                 # React entry point
├── styles.css               # UI styles
├── index.html               # HTML template
├── vite.config.ts           # Vite config with /api proxy
├── package.json             # Frontend dependencies and scripts
└── assets/                  # README SVG graphics
```

---

## Contributing

1. Fork the repository.
2. Create a feature branch (`git checkout -b feature/your-feature`).
3. Commit your changes (`git commit -m "Add your feature"`).
4. Push to the branch (`git push origin feature/your-feature`).
5. Open a pull request describing what changed and why.

<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./assets/liftoff-orbit-dark.svg">
  <img alt="Now go build something." src="./assets/liftoff-orbit-light.svg" width="100%">
</picture>
</p>
