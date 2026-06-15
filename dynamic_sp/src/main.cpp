#include "Graph.h"
#include "DijkstraEngine.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <memory>

// ─── Colour helpers (ANSI) ───────────────────────────────────────────────────
namespace col {
    const char* rst  = "\033[0m";
    const char* bold = "\033[1m";
    const char* grn  = "\033[32m";
    const char* cyn  = "\033[36m";
    const char* yel  = "\033[33m";
    const char* red  = "\033[31m";
    const char* mag  = "\033[35m";
    const char* blu  = "\033[34m";
}

static void printBanner() {
    std::cout << col::bold << col::cyn
        << "╔══════════════════════════════════════════════════════╗\n"
        << "║      Dynamic Shortest Path Engine  (C++17)           ║\n"
        << "║      Incremental Dijkstra on Live Graph              ║\n"
        << "╚══════════════════════════════════════════════════════╝\n"
        << col::rst;
}

static void printHelp() {
    std::cout << col::bold << col::yel << "\n── Commands ──────────────────────────────────────────\n" << col::rst;
    std::cout
        << col::grn << "  add <u> <v> <w>       " << col::rst << "Add edge (u,v) with weight w\n"
        << col::grn << "  del <u> <v>           " << col::rst << "Delete edge (u,v)\n"
        << col::grn << "  update <u> <v> <w>    " << col::rst << "Update weight of edge (u,v) to w\n"
        << col::grn << "  path <target>         " << col::rst << "Shortest path from source to target\n"
        << col::grn << "  dist <target>         " << col::rst << "Distance only from source to target\n"
        << col::grn << "  allpaths              " << col::rst << "Show distances to all nodes from source\n"
        << col::grn << "  source <node>         " << col::rst << "Change the source node (triggers full recompute)\n"
        << col::grn << "  graph                 " << col::rst << "Print adjacency list\n"
        << col::grn << "  info                  " << col::rst << "Graph statistics\n"
        << col::grn << "  load <preset>         " << col::rst << "Load example graph  [small | medium | disconnected]\n"
        << col::grn << "  reset                 " << col::rst << "Clear the entire graph\n"
        << col::grn << "  help                  " << col::rst << "Show this menu\n"
        << col::grn << "  quit                  " << col::rst << "Exit\n";
    std::cout << col::yel << "──────────────────────────────────────────────────────\n" << col::rst;
}

// ─── Tokenizer ───────────────────────────────────────────────────────────────
static std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> toks;
    std::istringstream ss(line);
    std::string t;
    while (ss >> t) toks.push_back(t);
    return toks;
}

// ─── Preset graphs ───────────────────────────────────────────────────────────
static void loadPreset(Graph& g, const std::string& name) {
    // preset: small — 5-node graph
    if (name == "small") {
        g.addEdge(1, 2, 4);
        g.addEdge(1, 3, 2);
        g.addEdge(2, 3, 5);
        g.addEdge(2, 4, 10);
        g.addEdge(3, 5, 3);
        g.addEdge(4, 5, 4);
        g.addEdge(4, 6, 11);
        g.addEdge(5, 6, 7);
        std::cout << col::grn << "  Loaded 'small' preset (6 nodes, 8 edges, source=1)\n" << col::rst;
    }
    // preset: medium — 10-node graph
    else if (name == "medium") {
        auto edges = std::vector<std::tuple<int,int,double>>{
            {1,2,7},{1,3,9},{1,6,14},{2,3,10},{2,4,15},
            {3,4,11},{3,6,2},{4,5,6},{5,6,9},{5,7,3},
            {6,7,8},{7,8,5},{7,9,4},{8,9,2},{8,10,6},
            {9,10,1}
        };
        for (auto [u,v,w] : edges) g.addEdge(u,v,w);
        std::cout << col::grn << "  Loaded 'medium' preset (10 nodes, 16 edges, source=1)\n" << col::rst;
    }
    // preset: disconnected — two components
    else if (name == "disconnected") {
        g.addEdge(1, 2, 3);
        g.addEdge(2, 3, 4);
        g.addEdge(4, 5, 2);   // separate component
        g.addEdge(5, 6, 1);
        std::cout << col::grn << "  Loaded 'disconnected' preset (6 nodes, 2 components, source=1)\n" << col::rst;
    }
    else {
        std::cout << col::red << "  Unknown preset. Available: small | medium | disconnected\n" << col::rst;
    }
}

// ─── Path display ─────────────────────────────────────────────────────────────
static void displayPath(const PathResult& res, int src, int tgt) {
    if (!res.reachable()) {
        std::cout << col::red << "  No path exists from " << src << " to " << tgt << col::rst << "\n";
        return;
    }
    std::cout << col::bold << "  Distance: " << col::grn
              << std::fixed << std::setprecision(2) << res.distance << col::rst << "\n";
    std::cout << col::bold << "  Path:     " << col::cyn;
    for (int i = 0; i < (int)res.path.size(); ++i) {
        if (i) std::cout << col::rst << " -> " << col::cyn;
        std::cout << res.path[i];
    }
    std::cout << col::rst << "\n";
}

// ─── Main REPL ───────────────────────────────────────────────────────────────
int main() {
    printBanner();

    int sourceNode = 1;
    Graph graph;
    std::unique_ptr<DijkstraEngine> engine;

    auto rebuildEngine = [&]() {
        if (graph.hasNode(sourceNode))
            engine = std::make_unique<DijkstraEngine>(graph, sourceNode);
        else
            engine.reset();
    };

    std::cout << "\n" << col::mag
              << "  Default source node: 1  (change with 'source <n>')\n"
              << "  Type 'help' for commands or 'load small' to try an example.\n"
              << col::rst << "\n";

    std::string line;
    while (true) {
        std::cout << col::bold << col::blu << "DSP> " << col::rst;
        if (!std::getline(std::cin, line)) break;
        auto tok = tokenize(line);
        if (tok.empty()) continue;

        const std::string& cmd = tok[0];

        try {
            // ── add u v w ────────────────────────────────────────────────
            if (cmd == "add") {
                if (tok.size() != 4) throw std::runtime_error("Usage: add <u> <v> <w>");
                int u = std::stoi(tok[1]), v = std::stoi(tok[2]);
                double w = std::stod(tok[3]);
                graph.addEdge(u, v, w);
                std::cout << col::grn << "  ✓ Edge (" << u << "," << v << ") added, weight=" << w << col::rst << "\n";

                if (!engine) {
                    if (graph.hasNode(sourceNode)) rebuildEngine();
                } else {
                    engine->onEdgeAdded(u, v, w);
                }
            }
            // ── del u v ──────────────────────────────────────────────────
            else if (cmd == "del") {
                if (tok.size() != 3) throw std::runtime_error("Usage: del <u> <v>");
                int u = std::stoi(tok[1]), v = std::stoi(tok[2]);
                double oldW = graph.getWeight(u, v);
                graph.removeEdge(u, v);
                std::cout << col::yel << "  ✓ Edge (" << u << "," << v << ") removed." << col::rst << "\n";
                if (engine) engine->onEdgeRemoved(u, v, oldW);
            }
            // ── update u v w ──────────────────────────────────────────────
            else if (cmd == "update") {
                if (tok.size() != 4) throw std::runtime_error("Usage: update <u> <v> <w>");
                int u = std::stoi(tok[1]), v = std::stoi(tok[2]);
                double newW = std::stod(tok[3]);
                double oldW = graph.getWeight(u, v);
                graph.updateWeight(u, v, newW);
                std::cout << col::grn << "  ✓ Edge (" << u << "," << v << ") weight: "
                          << oldW << " → " << newW << col::rst << "\n";
                if (engine) {
                    if (newW < oldW) engine->onWeightDecreased(u, v, newW);
                    else             engine->onWeightIncreased(u, v, newW);
                }
            }
            // ── path target ───────────────────────────────────────────────
            else if (cmd == "path") {
                if (tok.size() != 2) throw std::runtime_error("Usage: path <target>");
                int tgt = std::stoi(tok[1]);
                if (!engine) throw std::runtime_error("Graph is empty or source not set.");
                if (!graph.hasNode(tgt)) throw std::runtime_error("Node " + tok[1] + " not in graph.");
                auto res = engine->query(tgt);
                displayPath(res, engine->source(), tgt);
            }
            // ── dist target ───────────────────────────────────────────────
            else if (cmd == "dist") {
                if (tok.size() != 2) throw std::runtime_error("Usage: dist <target>");
                int tgt = std::stoi(tok[1]);
                if (!engine) throw std::runtime_error("Graph is empty or source not set.");
                if (!graph.hasNode(tgt)) throw std::runtime_error("Node " + tok[1] + " not in graph.");
                double d = engine->distTo(tgt);
                if (d == INF)
                    std::cout << col::red << "  Unreachable\n" << col::rst;
                else
                    std::cout << col::grn << "  " << d << col::rst << "\n";
            }
            // ── allpaths ──────────────────────────────────────────────────
            else if (cmd == "allpaths") {
                if (!engine) throw std::runtime_error("Graph is empty or source not set.");
                engine->printDistances();
            }
            // ── source n ──────────────────────────────────────────────────
            else if (cmd == "source") {
                if (tok.size() != 2) throw std::runtime_error("Usage: source <node>");
                int s = std::stoi(tok[1]);
                if (!graph.hasNode(s)) throw std::runtime_error("Node " + tok[1] + " not in graph.");
                sourceNode = s;
                rebuildEngine();
                std::cout << col::grn << "  ✓ Source changed to " << sourceNode
                          << "  (full recompute done)\n" << col::rst;
            }
            // ── graph ─────────────────────────────────────────────────────
            else if (cmd == "graph") {
                std::cout << col::bold << "  Adjacency list:\n" << col::rst;
                graph.printAdjacency();
            }
            // ── info ──────────────────────────────────────────────────────
            else if (cmd == "info") {
                std::cout << col::bold << "  Graph info:\n" << col::rst
                          << "    Nodes  : " << graph.nodeCount() << "\n"
                          << "    Edges  : " << graph.edgeCount() << "\n"
                          << "    Source : " << sourceNode << "\n";
            }
            // ── load preset ───────────────────────────────────────────────
            else if (cmd == "load") {
                if (tok.size() != 2) throw std::runtime_error("Usage: load <preset>");
                sourceNode = 1;
                loadPreset(graph, tok[1]);
                rebuildEngine();
            }
            // ── reset ─────────────────────────────────────────────────────
            else if (cmd == "reset") {
                graph = Graph{};
                engine.reset();
                sourceNode = 1;
                std::cout << col::yel << "  Graph cleared.\n" << col::rst;
            }
            // ── help ──────────────────────────────────────────────────────
            else if (cmd == "help") {
                printHelp();
            }
            // ── quit ──────────────────────────────────────────────────────
            else if (cmd == "quit" || cmd == "exit" || cmd == "q") {
                std::cout << col::mag << "  Goodbye!\n" << col::rst;
                break;
            }
            else {
                std::cout << col::red << "  Unknown command '" << cmd
                          << "'. Type 'help' for a list.\n" << col::rst;
            }
        }
        catch (const std::exception& ex) {
            std::cout << col::red << "  Error: " << ex.what() << col::rst << "\n";
        }
    }
    return 0;
}
