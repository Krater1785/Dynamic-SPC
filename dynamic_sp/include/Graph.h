#pragma once
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <limits>
#include <stdexcept>
#include <string>

static constexpr double INF = std::numeric_limits<double>::infinity();

// Represents one end of an edge: (neighbor, weight)
struct Neighbor {
    int node;
    double weight;
};

class Graph {
public:
    // Edge operations
    void addEdge(int u, int v, double w);
    void removeEdge(int u, int v);
    void updateWeight(int u, int v, double w);

    // Accessors
    bool hasEdge(int u, int v) const;
    double getWeight(int u, int v) const;
    const std::vector<Neighbor>& neighbors(int node) const;
    const std::unordered_set<int>& nodes() const;
    int nodeCount() const;
    int edgeCount() const;

    // Helpers
    void ensureNode(int n);
    bool hasNode(int n) const;
    void printAdjacency() const;

private:
    std::unordered_map<int, std::vector<Neighbor>> adj_;
    // edge_set_: canonical key = min(u,v)*MAX + max(u,v)
    std::unordered_map<long long, double> edgeWeights_;
    std::unordered_set<int> nodeSet_;
    int edgeCount_ = 0;

    static long long edgeKey(int u, int v) {
        int lo = std::min(u, v), hi = std::max(u, v);
        return (long long)lo * 1'000'000LL + hi;
    }

    void removeNeighbor(int from, int to);
};
