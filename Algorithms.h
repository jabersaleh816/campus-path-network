#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "Graph.h"

// Prim's algorithm starting from vertex 0.
// Returns exists=false (empty edges, weight 0) if the graph is not connected.
MSTResult minimumSpanningTree(const Graph& graph);

// Dijkstra's algorithm from source to target (positive weights).
// Returns exists=false (empty path, weight 0) if target is unreachable.
PathResult shortestPath(const Graph& graph,
                        int source, int target);

#endif // ALGORITHMS_H
