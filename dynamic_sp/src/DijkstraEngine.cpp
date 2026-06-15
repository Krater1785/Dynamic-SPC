#include "DijkstraEngine.h"
#include <queue>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <vector>

using PQ = std::priority_queue<std::pair<double,int>,
                               std::vector<std::pair<double,int>>,
                               std::greater<std::pair<double,int>>>;

// ─── Constructor ────────────────────────────────────────────────────────────

DijkstraEngine::DijkstraEngine(const Graph& g, int source)
    : g_(g), source_(source) {
    recompute();
}

// ─── Full recompute ──────────────────────────────────────────────────────────

void DijkstraEngine::initDistances() {
    dist_.clear();
    parent_.clear();
    for (int n : g_.nodes()) {
        dist_[n]   = INF;
        parent_[n] = -1;
    }
    dist_[source_] = 0.0;
}

void DijkstraEngine::recompute() {
    initDistances();
    PQ pq;
    pq.push({0.0, source_});

    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist_[u]) continue;          // stale entry
        for (const auto& nb : g_.neighbors(u)) {
            double nd = dist_[u] + nb.weight;
            if (nd < dist_[nb.node]) {
                dist_[nb.node]   = nd;
                parent_[nb.node] = u;
                pq.push({nd, nb.node});
            }
        }
    }
}

// ─── Incremental: edge added ─────────────────────────────────────────────────
// A new edge (u,v,w) can only improve distances.
// We try to relax through it and propagate if either endpoint's path improves.

void DijkstraEngine::onEdgeAdded(int u, int v, double w) {
    // Ensure new nodes are tracked (graph may have grown)
    if (!dist_.count(u)) { dist_[u] = INF; parent_[u] = -1; }
    if (!dist_.count(v)) { dist_[v] = INF; parent_[v] = -1; }

    PQ pq;
    // Try relaxing u->v and v->u
    auto tryRelax = [&](int from, int to, double wt) {
        if (dist_[from] < INF) {
            double nd = dist_[from] + wt;
            if (nd < dist_[to]) {
                dist_[to]   = nd;
                parent_[to] = from;
                pq.push({nd, to});
            }
        }
    };
    tryRelax(u, v, w);
    tryRelax(v, u, w);

    // Standard Dijkstra relaxation from improved nodes
    while (!pq.empty()) {
        auto [d, node] = pq.top(); pq.pop();
        if (d > dist_[node]) continue;
        for (const auto& nb : g_.neighbors(node)) {
            double nd = dist_[node] + nb.weight;
            if (nd < dist_[nb.node]) {
                dist_[nb.node]   = nd;
                parent_[nb.node] = node;
                pq.push({nd, nb.node});
            }
        }
    }
}

// ─── Incremental: weight decreased ──────────────────────────────────────────
// Same as edge addition: can only improve paths. Forward-propagate.

void DijkstraEngine::onWeightDecreased(int u, int v, double newW) {
    onEdgeAdded(u, v, newW);   // logic is identical
}

// ─── Incremental: edge removed / weight increased ────────────────────────────
// Removing an edge or increasing weight may invalidate some shortest paths.
// Strategy: identify all nodes whose SPT path used this edge, reset them,
// then re-run Dijkstra seeded with all still-valid distances.

void DijkstraEngine::onEdgeRemoved(int u, int v, double /*oldW*/) {
    // Find all nodes whose SPT parent edge passes through (u,v) or (v,u)
    // by doing a BFS/DFS over the parent tree from the "cut" endpoints.
    std::vector<int> toReset;

    // Check if v's shortest path used edge u->v
    auto pathUsesEdge = [&](int node, int par) -> bool {
        return parent_.count(node) && parent_[node] == par;
    };

    // BFS from v if its parent was u
    if (pathUsesEdge(v, u)) {
        std::vector<int> stk = {v};
        while (!stk.empty()) {
            int cur = stk.back(); stk.pop_back();
            toReset.push_back(cur);
            // Find children of cur in SPT
            for (int n : g_.nodes()) {
                if (parent_.count(n) && parent_[n] == cur)
                    stk.push_back(n);
            }
        }
    }
    // Also from u if its parent was v
    if (pathUsesEdge(u, v)) {
        std::vector<int> stk = {u};
        while (!stk.empty()) {
            int cur = stk.back(); stk.pop_back();
            toReset.push_back(cur);
            for (int n : g_.nodes()) {
                if (parent_.count(n) && parent_[n] == cur)
                    stk.push_back(n);
            }
        }
    }

    if (toReset.empty()) return;   // edge wasn't in SPT, nothing to do

    // Reset affected nodes
    for (int n : toReset) {
        dist_[n]   = INF;
        parent_[n] = -1;
    }

    // Re-seed priority queue with all unaffected finite distances
    PQ pq;
    for (auto& [n, d] : dist_) {
        if (d < INF) pq.push({d, n});
    }

    // Dijkstra from all seed points
    while (!pq.empty()) {
        auto [d, node] = pq.top(); pq.pop();
        if (d > dist_[node]) continue;
        for (const auto& nb : g_.neighbors(node)) {
            double nd = dist_[node] + nb.weight;
            if (nd < dist_[nb.node]) {
                dist_[nb.node]   = nd;
                parent_[nb.node] = node;
                pq.push({nd, nb.node});
            }
        }
    }
}

void DijkstraEngine::onWeightIncreased(int u, int v, double /*newW*/) {
    // Treat like a removal + re-add; re-running from affected subtree is safest
    onEdgeRemoved(u, v, 0);    // invalidate subtree
    // Re-seed is already done inside onEdgeRemoved; the new weight is in graph
    // so the relaxation pass picks it up automatically.
}

// ─── Change source ───────────────────────────────────────────────────────────

void DijkstraEngine::setSource(int src) {
    source_ = src;
    recompute();
}

// ─── Query ───────────────────────────────────────────────────────────────────

double DijkstraEngine::distTo(int target) const {
    auto it = dist_.find(target);
    return (it != dist_.end()) ? it->second : INF;
}

PathResult DijkstraEngine::query(int target) const {
    PathResult res;
    res.distance = distTo(target);

    if (!res.reachable()) return res;

    // Reconstruct path by walking parent pointers
    std::vector<int> rev;
    int cur = target;
    int safety = (int)dist_.size() + 2;
    while (cur != -1 && safety-- > 0) {
        rev.push_back(cur);
        if (cur == source_) break;
        auto pit = parent_.find(cur);
        cur = (pit != parent_.end()) ? pit->second : -1;
    }
    std::reverse(rev.begin(), rev.end());
    res.path = std::move(rev);
    return res;
}

// ─── Debug ───────────────────────────────────────────────────────────────────

void DijkstraEngine::printDistances() const {
    std::vector<int> sorted;
    for (auto& [n, _] : dist_) sorted.push_back(n);
    std::sort(sorted.begin(), sorted.end());

    std::cout << "  Distances from source " << source_ << ":\n";
    for (int n : sorted) {
        std::cout << "    Node " << std::setw(4) << n << " : ";
        if (dist_.at(n) == INF)
            std::cout << "unreachable";
        else
            std::cout << std::fixed << std::setprecision(2) << dist_.at(n);
        std::cout << "\n";
    }
}
