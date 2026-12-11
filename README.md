# Campus Path Network — Prim & Dijkstra

C++17 project that computes, on the same undirected weighted campus graph:

* a **minimum spanning tree** (Prim, starting from vertex 0), and
* a **shortest path** between two buildings (Dijkstra).

## Team members

* יובל מיטרני
* אילי ספורמס
* סאלח גבר

## Git repository

* **GitHub**: https://github.com/jabersaleh816/campus-path-network
* **Commit**: ea6e63b7fe60d546c1d516fe0a3b872647f9b9de

## Files

| File | Content |
|------|---------|
| `Graph.h` | `Edge`, `Graph`, `MSTResult`, `PathResult` |
| `Algorithms.h` | `minimumSpanningTree`, `shortestPath` declarations |
| `Algorithms.cpp` | Adjacency-list construction, Prim, Dijkstra (no `main`) |
| `main.cpp` | Reads input, calls the algorithms, prints the output |
| `tests.cpp` | doctest tests, MST brute-force oracle, independent exhaustive shortest-path checker |
| `doctest.h` | doctest 2.4.11 (single header) |
| `testdata/` | Input/expected-output pairs |

Internal representation: **adjacency lists** (each undirected edge stored in both
directions), shared by Prim and Dijkstra, both using `std::priority_queue` with
lazy deletion of stale entries.

## Compiler

Tested with `g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`.

## Build and run (commands tested)

```bash
g++ -std=c++17 -Wall -Wextra main.cpp Algorithms.cpp -o campus
g++ -std=c++17 -Wall -Wextra tests.cpp Algorithms.cpp -o tests
./campus < testdata/sample.in
./tests
```

Compare against an expected output:

```bash
./campus < testdata/sample.in | diff - testdata/sample.out && echo OK
```

## Test data

| Input | Description |
|-------|-------------|
| `sample.in` / `sample.out` | Example from the assignment |
| `single.in` / `single.out` | One building |
| `disconnected.in` / `disconnected.out` | Disconnected campus, source and target in different components |
| `closure_AC.in` / `closure_AC.out` | Sample graph after closing segment A–C |
| `counterexample.in` / `counterexample.out` | MST does not preserve shortest paths (X–Z) |
