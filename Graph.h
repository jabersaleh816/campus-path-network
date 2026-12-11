#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>

// One walking-path segment between two buildings (undirected).
struct Edge {
    int u;
    int v;
    long long weight;
};

// Buildings are identified by their index in `names`.
struct Graph {
    std::vector<std::string> names;
    std::vector<Edge> edges;
};

struct MSTResult {
    bool exists;
    long long totalWeight;
    std::vector<Edge> selectedEdges;
};

struct PathResult {
    bool exists;
    long long totalWeight;
    std::vector<int> vertices;
};

#endif // GRAPH_H
