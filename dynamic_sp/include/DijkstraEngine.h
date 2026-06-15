#pragma once
#include "Graph.h"
#include <unordered_map>
#include <vector>
#include <queue>
#include <string>

struct PathResult {
    double distance;
    std::vector<int> path;    // empty if unreachable
    bool reachable() const { return distance < INF; }
};

// Maintains a shortest-path tree rooted at a fixed source.
// Supports incremental recomputation on graph mutations.
class DijkstraEngine {
public:
    explicit DijkstraEngine(const Graph& g, int source);

    // Re-run from scratch (full Dijkstra)
    void recompute();

    // Incremental updates — only re-expand affected subgraph
    void onEdgeAdded(int u, int v, double w);
    void onEdgeRemoved(int u, int v, double oldW);
    void onWeightDecreased(int u, int v, double newW);
    void onWeightIncreased(int u, int v, double newW);

    // Query
    PathResult query(int target) const;
    double distTo(int target) const;
    int source() const { return source_; }

    // Change source and recompute
    void setSource(int src);

    // Debug
    void printDistances() const;

private:
    const Graph& g_;
    int source_;
    std::unordered_map<int, double> dist_;
    std::unordered_map<int, int>    parent_; // parent in SPT (-1 = root/none)

    void initDistances();
    void relaxEdge(int u, int v, double w,
                   std::priority_queue<std::pair<double,int>,
                       std::vector<std::pair<double,int>>,
                       std::greater<>>& pq);
};
