#include <map>
#include <set>
#include <utility>

#include <string>
#include <vector>
#include <unordered_map>
#include <stack>
#include <algorithm>
#include <cassert>

class PhasedAssemblyGraph {
public:
    // Add a node with identifier and optional sequence string.
    void addNode(const std::string& id, const std::string& seq = "") {
        // Ensure node exists; default-construct if already present.
        nodes_[id] = Node{id, seq};
        // Ensure adjacency list entry exists.
        adj_[id];
    }

    // Add a directed edge from 'from' to 'to' annotated with a phase (0 or 1).
    void addEdge(const std::string& from, const std::string& to, int phase) {
        assert(phase == 0 || phase == 1 && "Phase must be 0 or 1");
        // Both endpoints must exist.
        assert(nodes_.find(from) != nodes_.end() && "Source node missing");
        assert(nodes_.find(to) != nodes_.end() && "Destination node missing");
        adj_[from].push_back({to, phase});
    }

    // Return a haplotype‑consistent path from start to end for the given phase.
    // If no such path exists, an empty vector is returned.
    std::vector<std::string> getHaplotypePath(const std::string& start,
                                              const std::string& end,
                                              int phase) const {
        assert(phase == 0 || phase == 1 && "Phase must be 0 or 1");
        if (nodes_.find(start) == nodes_.end() || nodes_.find(end) == nodes_.end()) {
            return {};
        }

        // Depth‑first search with explicit stack to avoid recursion limits.
        struct Frame {
            std::string node;
            std::vector<std::string> path;
        };
        std::stack<Frame> st;
        st.push({start, {start}});
        // Track visited nodes per phase to prevent infinite loops in cyclic graphs.
        std::unordered_map<std::string, int> visited_phase; // node -> last visited phase

        while (!st.empty()) {
            Frame cur = st.top();
            st.pop();

            if (cur.node == end) {
                return cur.path;
            }

            // Mark visited for this phase.
            visited_phase[cur.node] = phase;

            const auto it = adj_.find(cur.node);
            if (it == adj_.end()) continue;
            const auto& neighbours = it->second;
            for (const auto& [nbr, edge_phase] : neighbours) {
                if (edge_phase != phase) continue; // phase mismatch
                // Avoid revisiting nodes already explored on this phase.
                auto vit = visited_phase.find(nbr);
                if (vit != visited_phase.end() && vit->second == phase) continue;
                std::vector<std::string> new_path = cur.path;
                new_path.push_back(nbr);
                st.push({nbr, std::move(new_path)});
            }
        }
        return {}; // No path found.
    }

private:
    struct Node {
        std::string id;
        std::string seq;
    };
    // Node storage.
    std::unordered_map<std::string, Node> nodes_;
    // Adjacency list: from -> list of (to, phase).
    std::unordered_map<std::string, std::vector<std::pair<std::string, int>>> adj_;
};
