#include <vector>
#include <string>

#include <iostream>
#include <cassert>
#include "core.cpp"   // Include implementation directly for this self‑contained example.

int main() {
    // Basic graph construction test.
    PhasedAssemblyGraph graph;
    graph.addNode("A", "ATG");
    graph.addNode("B", "CGA");
    graph.addNode("C", "TTC");
    graph.addNode("D", "GGA");

    // Phase 0 path A -> B -> C
    graph.addEdge("A", "B", 0);
    graph.addEdge("B", "C", 0);
    // Phase 1 path A -> D -> C
    graph.addEdge("A", "D", 1);
    graph.addEdge("D", "C", 1);
    // Introduce a cycle on phase 0: C -> A
    graph.addEdge("C", "A", 0);

    // Test phase‑0 haplotype path.
    {
        auto path = graph.getHaplotypePath("A", "C", 0);
        std::vector<std::string> expected = {"A", "B", "C"};
        assert(path == expected && "Phase 0 path A->C should be A,B,C");
    }

    // Test phase‑1 haplotype path.
    {
        auto path = graph.getHaplotypePath("A", "C", 1);
        std::vector<std::string> expected = {"A", "D", "C"};
        assert(path == expected && "Phase 1 path A->C should be A,D,C");
    }

    // Test non‑existent phase‑1 edge (B is not reachable on phase 1).
    {
        auto path = graph.getHaplotypePath("A", "B", 1);
        assert(path.empty() && "Phase 1 path A->B should not exist");
    }

    // Test start or end missing.
    {
        auto path = graph.getHaplotypePath("X", "C", 0);
        assert(path.empty() && "Missing start node should yield empty path");
        path = graph.getHaplotypePath("A", "Y", 0);
        assert(path.empty() && "Missing end node should yield empty path");
    }

    // Test that cycle does not cause infinite loop.
    {
        auto path = graph.getHaplotypePath("C", "B", 0);
        // Expected path: C -> A -> B (following phase 0 edges)
        std::vector<std::string> expected = {"C", "A", "B"};
        assert(path == expected && "Cycle handling failed for C->B on phase 0");
    }

    // All assertions passed.
    std::cout << "All unit tests passed.\n";
    return 0;
}
