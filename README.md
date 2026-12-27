<!-- readme-templates:project -->
<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./assets/liftoff-hero-dark.svg">
  <img alt="Tree009. A rocket launch drawn like a long-exposure photograph, its trail curving over water. First command: git clone https://github.com/Alok1300/Tree009.git" src="./assets/liftoff-hero-light.svg" width="100%">
</picture>
</p>

<p align="center"><b>Tree009</b></p>

```bash
git clone https://github.com/Alok1300/Tree009.git
```

<p align="center"><a href="#project-overview">Project overview</a> · <a href="#installation">Installation</a> · <a href="#technologies-used">Technologies used</a> · <a href="#project-structure">Project structure</a> · <a href="#contributing">Contributing</a></p>

## Project overview

Requires CMake ≥ 3.14, a C++17 compiler, and internet access on first configure (fetches cpp-httplib and nlohmann/json).

    cmake -S . -B build && cmake --build build -j
    ./build/btree_tests            # invariant tests (degrees 2-5, ascending/descending/random)
    ./build/btree_server 8080      # REST API on http://localhost:8080

## Installation

<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./assets/liftoff-plan-dark.svg">
  <img alt="The flight plan for installing: Clone (Get the code), then Install (Get the packages)." src="./assets/liftoff-plan-light.svg" width="100%">
</picture>
</p>

```bash
git clone https://github.com/Alok1300/Tree009.git
cd Tree009
npm install
```

## Technologies used

- C++
- TypeScript
- CSS
- CMake
- HTML
- C

## Project structure

```text
Tree009/
├── Api.cpp
├── Api.h
├── api.ts
├── App.tsx
├── btree-visualizer-full.zip
├── BTree.cpp
├── BTree.h
├── BTreeNode.cpp
├── BTreeNode.h
├── CMakeLists.txt
├── index.html
├── main.cpp
├── main.tsx
├── package-lock.json
├── package.json
├── README.md
├── styles.css
├── test_btree.cpp
└── … 5 more
```

## Contributing

1. Fork the repository.
2. Create a branch for your change.
3. Commit and push it.
4. Open a pull request that says what changed and why.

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

<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./assets/liftoff-orbit-dark.svg">
  <img alt="Now go build something." src="./assets/liftoff-orbit-light.svg" width="100%">
</picture>
</p>
