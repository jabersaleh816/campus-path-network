#include "Algorithms.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <tuple>
#include <utility>

namespace {

// Adjacency-list entry. `edgeIndex` points back into graph.edges so that
// Prim can return the original Edge objects.
struct Neighbor {
    int to;
    long long weight;
    int edgeIndex;
};

using AdjacencyList = std::vector<std::vector<Neighbor>>;

// Builds an adjacency list from the edge list. The graph is undirected,
// so every edge is stored in both directions. Time and memory: O(n + m).
AdjacencyList buildAdjacencyList(const Graph& graph) {
    AdjacencyList adjacency(graph.names.size());
    for (int i = 0; i < static_cast<int>(graph.edges.size()); ++i) {
        const Edge& e = graph.edges[i];
        adjacency[e.u].push_back({e.v, e.weight, i});
        adjacency[e.v].push_back({e.u, e.weight, i});
    }
    return adjacency;
}

bool isValidVertex(const Graph& graph, int vertex) {
    return vertex >= 0 && vertex < static_cast<int>(graph.names.size());
}

} // namespace

MSTResult minimumSpanningTree(const Graph& graph) {
    const int n = static_cast<int>(graph.names.size());
    if (n == 0) {
        return {false, 0, {}};
    }

    const AdjacencyList adjacency = buildAdjacencyList(graph);

    // Queue entry: (edge weight, vertex outside the tree, edge index).
    // A min-heap ordered by weight; ties broken by vertex and edge index
    // so the result is deterministic.
    using Entry = std::tuple<long long, int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;

    std::vector<bool> inTree(n, false);
    MSTResult result{true, 0, {}};
    result.selectedEdges.reserve(n - 1);

    auto addVertex = [&](int vertex) {
        inTree[vertex] = true;
        for (const Neighbor& nb : adjacency[vertex]) {
            if (!inTree[nb.to]) {
                queue.emplace(nb.weight, nb.to, nb.edgeIndex);
            }
        }
    };

    addVertex(0);
    int connected = 1;

    while (!queue.empty() && connected < n) {
        auto [weight, vertex, edgeIndex] = queue.top();
        queue.pop();
        // Stale entry: both endpoints are already in the tree, so this edge
        // no longer crosses the cut and would close a cycle.
        if (inTree[vertex]) {
            continue;
        }
        // Lightest edge crossing the cut (tree, rest) -> safe by the cut property.
        result.selectedEdges.push_back(graph.edges[edgeIndex]);
        result.totalWeight += weight;
        addVertex(vertex);
        ++connected;
    }

    if (connected < n) {
        // Some building is unreachable from vertex 0: no spanning tree.
        return {false, 0, {}};
    }
    return result;
}

PathResult shortestPath(const Graph& graph, int source, int target) {
    if (!isValidVertex(graph, source) || !isValidVertex(graph, target)) {
        return {false, 0, {}};
    }
    if (source == target) {
        return {true, 0, {source}};
    }

    const int n = static_cast<int>(graph.names.size());
    const long long INF = std::numeric_limits<long long>::max();
    const AdjacencyList adjacency = buildAdjacencyList(graph);

    // dist[v]: length of the shortest source->v path found so far
    // (final once v is popped with an up-to-date entry).
    std::vector<long long> dist(n, INF);
    std::vector<int> parent(n, -1);
    std::vector<bool> finalized(n, false);

    using Entry = std::pair<long long, int>; // (tentative distance, vertex)
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;

    dist[source] = 0;
    queue.emplace(0, source);

    while (!queue.empty()) {
        auto [d, u] = queue.top();
        queue.pop();
        // Ignore outdated entries left behind by later improvements.
        if (finalized[u] || d > dist[u]) {
            continue;
        }
        finalized[u] = true;
        if (u == target) {
            break; // dist[target] is final; no need to continue.
        }
        for (const Neighbor& nb : adjacency[u]) {
            if (!finalized[nb.to] && dist[u] + nb.weight < dist[nb.to]) {
                dist[nb.to] = dist[u] + nb.weight;
                parent[nb.to] = u;
                queue.emplace(dist[nb.to], nb.to);
            }
        }
    }

    if (dist[target] == INF) {
        return {false, 0, {}};
    }

    // Reconstruct the path by following parents back from the target.
    PathResult result{true, dist[target], {}};
    for (int v = target; v != -1; v = parent[v]) {
        result.vertices.push_back(v);
    }
    std::reverse(result.vertices.begin(), result.vertices.end());
    return result;
}
