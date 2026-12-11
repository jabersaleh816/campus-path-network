#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "Algorithms.h"

// Reads the campus description from standard input, runs Prim and Dijkstra
// and prints the results in the required format. All algorithmic work is
// done by minimumSpanningTree and shortestPath.
int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    int m = 0;
    if (!(std::cin >> n >> m)) {
        return 0;
    }

    Graph graph;
    graph.names.resize(n);
    std::unordered_map<std::string, int> idOf;
    for (int i = 0; i < n; ++i) {
        std::cin >> graph.names[i];
        idOf[graph.names[i]] = i;
    }

    graph.edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        std::string a;
        std::string b;
        long long w = 0;
        std::cin >> a >> b >> w;
        graph.edges.push_back({idOf.at(a), idOf.at(b), w});
    }

    std::string sourceName;
    std::string targetName;
    std::cin >> sourceName >> targetName;
    const int source = idOf.at(sourceName);
    const int target = idOf.at(targetName);

    const MSTResult mst = minimumSpanningTree(graph);
    const PathResult path = shortestPath(graph, source, target);

    std::cout << "MST\n";
    if (!mst.exists) {
        std::cout << "NONE\n";
    } else {
        // Each printed edge: lexicographically smaller name first.
        struct PrintedEdge {
            std::string first;
            std::string second;
            long long weight;
        };
        std::vector<PrintedEdge> printed;
        printed.reserve(mst.selectedEdges.size());
        for (const Edge& e : mst.selectedEdges) {
            std::string a = graph.names[e.u];
            std::string b = graph.names[e.v];
            if (b < a) {
                std::swap(a, b);
            }
            printed.push_back({a, b, e.weight});
        }
        // Order: by weight, then by the pair of endpoint names.
        std::sort(printed.begin(), printed.end(),
                  [](const PrintedEdge& x, const PrintedEdge& y) {
                      if (x.weight != y.weight) return x.weight < y.weight;
                      if (x.first != y.first) return x.first < y.first;
                      return x.second < y.second;
                  });
        std::cout << mst.totalWeight << ' ' << printed.size() << '\n';
        for (const PrintedEdge& e : printed) {
            std::cout << e.first << ' ' << e.second << ' ' << e.weight << '\n';
        }
    }

    std::cout << "DIJKSTRA\n";
    if (!path.exists) {
        std::cout << "NO_PATH\n";
    } else {
        std::cout << path.totalWeight << ' ' << path.vertices.size() - 1 << '\n';
        for (std::size_t i = 0; i < path.vertices.size(); ++i) {
            if (i > 0) std::cout << ' ';
            std::cout << graph.names[path.vertices[i]];
        }
        std::cout << '\n';
    }
    return 0;
}
