#include "Graph.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>

void Graph::ensureNode(int n) {
    if (nodeSet_.find(n) == nodeSet_.end()) {
        nodeSet_.insert(n);
        adj_[n]; // default-construct empty vector
    }
}

bool Graph::hasNode(int n) const {
    return nodeSet_.count(n) > 0;
}

bool Graph::hasEdge(int u, int v) const {
    return edgeWeights_.count(edgeKey(u, v)) > 0;
}

double Graph::getWeight(int u, int v) const {
    auto it = edgeWeights_.find(edgeKey(u, v));
    if (it == edgeWeights_.end())
        throw std::runtime_error("Edge (" + std::to_string(u) + "," + std::to_string(v) + ") does not exist.");
    return it->second;
}

const std::vector<Neighbor>& Graph::neighbors(int node) const {
    auto it = adj_.find(node);
    if (it == adj_.end())
        throw std::runtime_error("Node " + std::to_string(node) + " does not exist.");
    return it->second;
}

const std::unordered_set<int>& Graph::nodes() const {
    return nodeSet_;
}

int Graph::nodeCount() const { return (int)nodeSet_.size(); }
int Graph::edgeCount() const { return edgeCount_; }

void Graph::addEdge(int u, int v, double w) {
    if (w <= 0)
        throw std::runtime_error("Edge weight must be positive.");
    if (u == v)
        throw std::runtime_error("Self-loops are not supported.");
    if (hasEdge(u, v))
        throw std::runtime_error("Edge (" + std::to_string(u) + "," + std::to_string(v) + ") already exists. Use 'update' to change weight.");

    ensureNode(u);
    ensureNode(v);
    edgeWeights_[edgeKey(u, v)] = w;
    adj_[u].push_back({v, w});
    adj_[v].push_back({u, w});
    ++edgeCount_;
}

void Graph::removeNeighbor(int from, int to) {
    auto& vec = adj_[from];
    vec.erase(std::remove_if(vec.begin(), vec.end(),
        [to](const Neighbor& nb){ return nb.node == to; }), vec.end());
}

void Graph::removeEdge(int u, int v) {
    if (!hasEdge(u, v))
        throw std::runtime_error("Edge (" + std::to_string(u) + "," + std::to_string(v) + ") does not exist.");
    edgeWeights_.erase(edgeKey(u, v));
    removeNeighbor(u, v);
    removeNeighbor(v, u);
    --edgeCount_;
}

void Graph::updateWeight(int u, int v, double w) {
    if (w <= 0)
        throw std::runtime_error("Edge weight must be positive.");
    if (!hasEdge(u, v))
        throw std::runtime_error("Edge (" + std::to_string(u) + "," + std::to_string(v) + ") does not exist.");

    edgeWeights_[edgeKey(u, v)] = w;
    // Update both adjacency list directions
    for (auto& nb : adj_[u]) if (nb.node == v) { nb.weight = w; break; }
    for (auto& nb : adj_[v]) if (nb.node == u) { nb.weight = w; break; }
}

void Graph::printAdjacency() const {
    if (nodeSet_.empty()) {
        std::cout << "  (empty graph)\n";
        return;
    }
    // Print nodes in sorted order for readability
    std::vector<int> sorted(nodeSet_.begin(), nodeSet_.end());
    std::sort(sorted.begin(), sorted.end());
    for (int u : sorted) {
        std::cout << "  " << std::setw(4) << u << " -> ";
        const auto& nbrs = adj_.at(u);
        if (nbrs.empty()) {
            std::cout << "(isolated)";
        } else {
            for (const auto& nb : nbrs)
                std::cout << nb.node << "(w=" << nb.weight << ")  ";
        }
        std::cout << "\n";
    }
}
