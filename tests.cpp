#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Algorithms.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
namespace {

Graph makeGraph(const std::vector<std::string>& names,
                const std::vector<Edge>& edges) {
    return Graph{names, edges};
}

// The example graph from the assignment: A=0, B=1, C=2, D=3.
Graph sampleGraph() {
    return makeGraph({"A", "B", "C", "D"},
                     {{0, 1, 2}, {1, 2, 2}, {0, 2, 3},
                      {2, 3, 1}, {0, 3, 9}, {1, 3, 7}});
}

// Undirected edge key (smaller endpoint first) including the weight.
std::tuple<int, int, long long> key(const Edge& e) {
    return {std::min(e.u, e.v), std::max(e.u, e.v), e.weight};
}

// Returns the weight of edge {a,b} in the graph, or -1 if it does not exist.
long long edgeWeight(const Graph& g, int a, int b) {
    for (const Edge& e : g.edges) {
        if ((e.u == a && e.v == b) || (e.u == b && e.v == a)) return e.weight;
    }
    return -1;
}

// Minimal union-find, used only by the checkers (independent of Prim).
struct DisjointSet {
    std::vector<int> parent;
    explicit DisjointSet(int n) : parent(n) {
        for (int i = 0; i < n; ++i) parent[i] = i;
    }
    int find(int x) { return parent[x] == x ? x : parent[x] = find(parent[x]); }
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        parent[a] = b;
        return true;
    }
};

bool isConnected(const Graph& g) {
    const int n = static_cast<int>(g.names.size());
    DisjointSet ds(n);
    int components = n;
    for (const Edge& e : g.edges) {
        if (ds.unite(e.u, e.v)) --components;
    }
    return components <= 1;
}

// VALIDITY of an MST result: every edge belongs to the input, no duplicates,
// exactly n-1 edges, no cycle, all vertices connected, weight equals the sum.
void checkValidSpanningTree(const Graph& g, const MSTResult& r) {
    const int n = static_cast<int>(g.names.size());
    REQUIRE(r.exists);
    std::set<std::tuple<int, int, long long>> input;
    for (const Edge& e : g.edges) input.insert(key(e));

    std::set<std::tuple<int, int, long long>> seen;
    DisjointSet ds(n);
    long long sum = 0;
    for (const Edge& e : r.selectedEdges) {
        CHECK_MESSAGE(input.count(key(e)) == 1, "tree uses an edge not in the input");
        CHECK_MESSAGE(seen.insert(key(e)).second, "same edge selected twice");
        CHECK_MESSAGE(ds.unite(e.u, e.v), "selected edges contain a cycle");
        sum += e.weight;
    }
    CHECK_MESSAGE(r.selectedEdges.size() == static_cast<std::size_t>(n - 1),
                  "spanning tree must have n-1 edges");
    for (int v = 1; v < n; ++v) {
        CHECK_MESSAGE(ds.find(v) == ds.find(0), "tree does not reach every building");
    }
    CHECK_MESSAGE(r.totalWeight == sum, "totalWeight differs from the sum of edge weights");
}

// OPTIMALITY oracle for MST on small graphs: tries every subset of n-1 edges
// and returns the minimum weight of a spanning tree (-1 if none exists).
long long bruteForceMSTWeight(const Graph& g) {
    const int n = static_cast<int>(g.names.size());
    const int m = static_cast<int>(g.edges.size());
    if (n == 1) return 0;
    long long best = -1;
    for (int mask = 0; mask < (1 << m); ++mask) {
        if (__builtin_popcount(mask) != n - 1) continue;
        DisjointSet ds(n);
        bool acyclic = true;
        long long w = 0;
        for (int i = 0; i < m && acyclic; ++i) {
            if (mask & (1 << i)) {
                acyclic = ds.unite(g.edges[i].u, g.edges[i].v);
                w += g.edges[i].weight;
            }
        }
        if (acyclic && (best == -1 || w < best)) best = w;
    }
    return best;
}

// VALIDITY of a path result: starts at source, ends at target, consecutive
// vertices are joined by input edges, the weight matches, no repeated vertex.
void checkValidPath(const Graph& g, const PathResult& r, int source, int target) {
    REQUIRE(r.exists);
    REQUIRE_FALSE(r.vertices.empty());
    CHECK_MESSAGE(r.vertices.front() == source, "path must start at the source");
    CHECK_MESSAGE(r.vertices.back() == target, "path must end at the target");
    long long sum = 0;
    for (std::size_t i = 0; i + 1 < r.vertices.size(); ++i) {
        const long long w = edgeWeight(g, r.vertices[i], r.vertices[i + 1]);
        CHECK_MESSAGE(w > 0, "consecutive vertices are not joined by an input edge");
        sum += w;
    }
    CHECK_MESSAGE(r.totalWeight == sum, "totalWeight differs from the sum along the path");
    std::set<int> distinct(r.vertices.begin(), r.vertices.end());
    CHECK_MESSAGE(distinct.size() == r.vertices.size(), "path repeats a vertex");
}

// INDEPENDENT exhaustive checker for shortest paths (graphs with <= 5 vertices).
// Enumerates every simple path from source to target with DFS and returns the
// minimal length, or -1 if there is no path. It never calls shortestPath.
long long exhaustiveShortestDistance(const Graph& g, int source, int target) {
    const int n = static_cast<int>(g.names.size());
    if (source == target) return 0;
    std::vector<std::vector<std::pair<int, long long>>> adj(n);
    for (const Edge& e : g.edges) {
        adj[e.u].push_back({e.v, e.weight});
        adj[e.v].push_back({e.u, e.weight});
    }
    long long best = -1;
    std::vector<bool> onPath(n, false);
    std::function<void(int, long long)> dfs = [&](int u, long long length) {
        if (u == target) {
            if (best == -1 || length < best) best = length;
            return;
        }
        onPath[u] = true;
        for (const auto& [v, w] : adj[u]) {
            if (!onPath[v]) dfs(v, length + w);
        }
        onPath[u] = false;
    };
    dfs(source, 0);
    return best;
}

// Compares shortestPath against the exhaustive checker for every pair (s,t).
void compareAllPairsWithExhaustive(const Graph& g) {
    const int n = static_cast<int>(g.names.size());
    for (int s = 0; s < n; ++s) {
        for (int t = 0; t < n; ++t) {
            CAPTURE(s);
            CAPTURE(t);
            const long long expected = exhaustiveShortestDistance(g, s, t);
            const PathResult r = shortestPath(g, s, t);
            if (expected == -1) {
                CHECK_FALSE(r.exists);
                CHECK(r.vertices.empty());
                CHECK(r.totalWeight == 0);
            } else {
                checkValidPath(g, r, s, t);
                CHECK(r.totalWeight == expected);
            }
        }
    }
}

// Deterministic random small graph (<= 5 vertices) for the exhaustive checker.
Graph randomSmallGraph(std::mt19937& rng) {
    const int n = std::uniform_int_distribution<int>(1, 5)(rng);
    Graph g;
    for (int i = 0; i < n; ++i) g.names.push_back(std::string(1, static_cast<char>('A' + i)));
    std::uniform_int_distribution<int> coin(0, 1);
    std::uniform_int_distribution<int> weight(1, 10);
    for (int u = 0; u < n; ++u)
        for (int v = u + 1; v < n; ++v)
            if (coin(rng)) g.edges.push_back({u, v, weight(rng)});
    std::shuffle(g.edges.begin(), g.edges.end(), rng); // edge list is unsorted
    return g;
}

bool sameEdges(const std::vector<Edge>& a, const std::vector<Edge>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].u != b[i].u || a[i].v != b[i].v || a[i].weight != b[i].weight) return false;
    return true;
}

} // namespace

// ---------------------------------------------------------------------------
// (1) The sample graph from the assignment
// ---------------------------------------------------------------------------
TEST_CASE("1. sample graph - MST validity and optimal weight 5") {
    const Graph g = sampleGraph();
    const MSTResult r = minimumSpanningTree(g);
    checkValidSpanningTree(g, r);
    CHECK(r.totalWeight == 5);
    CHECK(r.totalWeight == bruteForceMSTWeight(g));
}

TEST_CASE("1. sample graph - shortest path A->D is A C D of length 4") {
    // Catches: returning the MST path A-B-C-D (5) or the direct edge A-D (9).
    const Graph g = sampleGraph();
    const PathResult r = shortestPath(g, 0, 3);
    checkValidPath(g, r, 0, 3);
    CHECK(r.totalWeight == 4);
    CHECK(r.vertices == std::vector<int>{0, 2, 3});
    compareAllPairsWithExhaustive(g);
}

// ---------------------------------------------------------------------------
// (2) A single building
// ---------------------------------------------------------------------------
TEST_CASE("2. single vertex - empty tree of weight 0 and path of length 0") {
    // Catches: treating n=1 as 'no tree', or failing when there are no edges.
    const Graph g = makeGraph({"A"}, {});
    const MSTResult mst = minimumSpanningTree(g);
    CHECK(mst.exists);
    CHECK(mst.totalWeight == 0);
    CHECK(mst.selectedEdges.empty());

    const PathResult p = shortestPath(g, 0, 0);
    CHECK(p.exists);
    CHECK(p.totalWeight == 0);
    CHECK(p.vertices == std::vector<int>{0});
}

// ---------------------------------------------------------------------------
// (3) Disconnected graph, source and target in different components
// ---------------------------------------------------------------------------
TEST_CASE("3. disconnected, s and t in different components - NONE and NO_PATH") {
    // Catches: returning a partial tree as if it were spanning; reading INF
    // as a valid distance; non-empty vector / non-zero weight on failure.
    const Graph g = makeGraph({"A", "B", "C", "D"}, {{0, 1, 3}, {2, 3, 4}});
    const MSTResult mst = minimumSpanningTree(g);
    CHECK_FALSE(mst.exists);
    CHECK(mst.selectedEdges.empty());
    CHECK(mst.totalWeight == 0);

    const PathResult p = shortestPath(g, 0, 2);
    CHECK_FALSE(p.exists);
    CHECK(p.vertices.empty());
    CHECK(p.totalWeight == 0);
    compareAllPairsWithExhaustive(g);
}

TEST_CASE("3b. isolated building - no spanning tree") {
    // Catches: Prim that stops early and only checks the edge count of the
    // part it reached, or a building with no edges at all being ignored.
    const Graph g = makeGraph({"A", "B", "C"}, {{0, 1, 1}});
    CHECK_FALSE(minimumSpanningTree(g).exists);
    CHECK_FALSE(shortestPath(g, 0, 2).exists);
}

// ---------------------------------------------------------------------------
// (4) Disconnected graph, source and target in the same component
// ---------------------------------------------------------------------------
TEST_CASE("4. disconnected, s and t in the same component - no MST but a path") {
    // Catches: aborting Dijkstra (or reporting NO_PATH) just because the
    // whole campus is not connected.
    // A-B 1, B-C 2, A-C 5 | D-E 1
    const Graph g = makeGraph({"A", "B", "C", "D", "E"},
                              {{0, 1, 1}, {1, 2, 2}, {0, 2, 5}, {3, 4, 1}});
    CHECK_FALSE(minimumSpanningTree(g).exists);

    const PathResult p = shortestPath(g, 0, 2);
    checkValidPath(g, p, 0, 2);
    CHECK(p.totalWeight == 3);
    compareAllPairsWithExhaustive(g);
}

// ---------------------------------------------------------------------------
// (5) Several optimal solutions
// ---------------------------------------------------------------------------
TEST_CASE("5. square with equal weights - several MSTs and several shortest paths") {
    // Four MSTs (weight 3) and two shortest A->C paths (length 2).
    // Checks properties and optimal values, not one specific answer.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{0, 1, 1}, {1, 2, 1}, {2, 3, 1}, {3, 0, 1}});
    const MSTResult mst = minimumSpanningTree(g);
    checkValidSpanningTree(g, mst);
    CHECK(mst.totalWeight == 3);
    CHECK(mst.totalWeight == bruteForceMSTWeight(g));

    const PathResult p = shortestPath(g, 0, 2);
    checkValidPath(g, p, 0, 2);
    CHECK(p.totalWeight == 2);
    CHECK(p.vertices.size() == 3);
    compareAllPairsWithExhaustive(g);
}

// ---------------------------------------------------------------------------
// (6) Shortest path uses several segments although a direct edge exists
// ---------------------------------------------------------------------------
TEST_CASE("6. multi-segment path is shorter than the direct edge") {
    // Catches: taking the direct edge s-t, or finalizing t when it is first
    // discovered instead of when it is popped with the minimum distance.
    // A-B 10 (direct), A-C 3, C-D 2, D-B 1  => A C D B with length 6.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{0, 1, 10}, {0, 2, 3}, {2, 3, 2}, {3, 1, 1}});
    const PathResult p = shortestPath(g, 0, 1);
    checkValidPath(g, p, 0, 1);
    CHECK(p.totalWeight == 6);
    CHECK(p.vertices == std::vector<int>{0, 2, 3, 1});
    CHECK(p.totalWeight < edgeWeight(g, 0, 1));
    compareAllPairsWithExhaustive(g);
}

// ---------------------------------------------------------------------------
// Additional tests
// ---------------------------------------------------------------------------
TEST_CASE("source equals target inside a larger graph") {
    // Catches: returning a cycle back to the source instead of a 0-edge path.
    const Graph g = sampleGraph();
    for (int v = 0; v < 4; ++v) {
        const PathResult p = shortestPath(g, v, v);
        CHECK(p.exists);
        CHECK(p.totalWeight == 0);
        CHECK(p.vertices == std::vector<int>{v});
    }
}

TEST_CASE("Dijkstra ignores stale queue entries after a distance improves") {
    // D is first reached with 100, then improved to 3; the stale (100, D)
    // entry must not overwrite the result or re-relax neighbours.
    // A-D 100, A-B 1, B-C 1, C-D 1, D-E 1
    const Graph g = makeGraph({"A", "B", "C", "D", "E"},
                              {{0, 3, 100}, {0, 1, 1}, {1, 2, 1}, {2, 3, 1}, {3, 4, 1}});
    const PathResult p = shortestPath(g, 0, 4);
    checkValidPath(g, p, 0, 4);
    CHECK(p.totalWeight == 4);
    compareAllPairsWithExhaustive(g);
}

TEST_CASE("Prim must not pick the globally lightest edge if it would close a cycle") {
    // After A-B and B-C, edge A-C (weight 2) is lighter than C-D (5) but
    // both its ends are already in the tree.
    const Graph g = makeGraph({"A", "B", "C", "D"},
                              {{0, 1, 1}, {1, 2, 1}, {0, 2, 2}, {2, 3, 5}});
    const MSTResult r = minimumSpanningTree(g);
    checkValidSpanningTree(g, r);
    CHECK(r.totalWeight == 7);
}

TEST_CASE("unsorted edge list and vertex 0 with a heavy edge") {
    // Catches: relying on the input order of edges, or starting elsewhere.
    const Graph g = makeGraph({"A", "B", "C", "D", "E"},
                              {{3, 4, 2}, {0, 4, 50}, {1, 2, 4}, {2, 3, 3}, {1, 4, 7}, {0, 1, 8}});
    const MSTResult r = minimumSpanningTree(g);
    checkValidSpanningTree(g, r);
    CHECK(r.totalWeight == bruteForceMSTWeight(g));
    compareAllPairsWithExhaustive(g);
}

TEST_CASE("large weights fit in long long") {
    const long long big = 1'000'000'000'000LL;
    const Graph g = makeGraph({"A", "B", "C"}, {{0, 1, big}, {1, 2, big}, {0, 2, 3 * big}});
    CHECK(minimumSpanningTree(g).totalWeight == 2 * big);
    CHECK(shortestPath(g, 0, 2).totalWeight == 2 * big);
}

TEST_CASE("the input graph is not modified") {
    const Graph g = sampleGraph();
    const Graph copy = g;
    (void)minimumSpanningTree(g);
    (void)shortestPath(g, 0, 3);
    CHECK(g.names == copy.names);
    CHECK(sameEdges(g.edges, copy.edges));
}

TEST_CASE("exhaustive checker sanity on hand-computed values") {
    // Makes sure the independent checker itself is right before trusting it.
    const Graph g = sampleGraph();
    CHECK(exhaustiveShortestDistance(g, 0, 3) == 4);
    CHECK(exhaustiveShortestDistance(g, 1, 3) == 3);
    CHECK(exhaustiveShortestDistance(g, 2, 2) == 0);
    const Graph split = makeGraph({"A", "B", "C"}, {{0, 1, 1}});
    CHECK(exhaustiveShortestDistance(split, 0, 2) == -1);
}

TEST_CASE("Dijkstra vs. exhaustive checker and Prim vs. brute force on random small graphs") {
    std::mt19937 rng(2026); // fixed seed: every failure is reproducible
    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomSmallGraph(rng);
        CAPTURE(iteration);
        compareAllPairsWithExhaustive(g);

        const MSTResult r = minimumSpanningTree(g);
        if (isConnected(g)) {
            checkValidSpanningTree(g, r);
            CHECK(r.totalWeight == bruteForceMSTWeight(g));
        } else {
            CHECK_FALSE(r.exists);
            CHECK(r.selectedEdges.empty());
            CHECK(r.totalWeight == 0);
        }
    }
}
