#include <utility>

#include <iostream>
#include <vector>
#include <cassert>
#include "core.cpp"   // bring in the implementation; compiled as a single translation unit

using namespace interval_kernel;

// Helper to build a graph from an edge list
static Graph build_graph(int n, const std::vector<std::pair<int,int>>& edges) {
    Graph g(n);
    for (auto [u,v] : edges) g.add_edge(u, v);
    return g;
}

// Unit tests ---------------------------------------------------------------
static void test_empty_graph() {
    Graph g = build_graph(0, {});
    bool reduced;
    Graph k = kernel_interval_editing(g, 0, reduced);
    assert(k.n == 0);
    assert(reduced);
}

static void test_isolated_vertices() {
    Graph g = build_graph(5, {});          // five isolated vertices
    bool reduced;
    Graph k = kernel_interval_editing(g, 2, reduced);
    assert(k.n == 0);                      // no C4s → kernel empty
    assert(reduced);
}

static void test_single_c4() {
    // vertices 0‑1‑2‑3 form a C4, no chords
    std::vector<std::pair<int,int>> edges = {{0,1},{1,2},{2,3},{3,0}};
    Graph g = build_graph(4, edges);
    bool reduced;
    Graph k = kernel_interval_editing(g, 1, reduced);
    assert(k.n == 4);                      // all four vertices belong to the C4
    assert(reduced);                       // 4 ≤ 4·1
    // verify that the kernel still contains the C4 edges
    assert(k.has_edge(0,1) && k.has_edge(1,2) && k.has_edge(2,3) && k.has_edge(3,0));
    assert(!k.has_edge(0,2) && !k.has_edge(1,3));
}

static void test_c4_with_extra_chord() {
    // same C4 plus a diagonal (0,2) – now the induced C4 disappears
    std::vector<std::pair<int,int>> edges = {{0,1},{1,2},{2,3},{3,0},{0,2}};
    Graph g = build_graph(4, edges);
    bool reduced;
    Graph k = kernel_interval_editing(g, 1, reduced);
    assert(k.n == 0);                      // no induced C4 remains
    assert(reduced);
}

static void test_two_disjoint_c4s() {
    // C4 on {0,1,2,3} and another on {4,5,6,7}
    std::vector<std::pair<int,int>> edges = {
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4}
    };
    Graph g = build_graph(8, edges);
    bool reduced;
    Graph k = kernel_interval_editing(g, 2, reduced);
    assert(k.n == 8);
    assert(reduced);                       // 8 ≤ 4·2
}

static void test_exceeding_bound() {
    // three disjoint C4s → 12 vertices, k = 2 (bound 8)
    std::vector<std::pair<int,int>> edges = {
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4},
        {8,9},{9,10},{10,11},{11,8}
    };
    Graph g = build_graph(12, edges);
    bool reduced;
    Graph k = kernel_interval_editing(g, 2, reduced);
    assert(k.n == 12);
    assert(!reduced);                      // kernel exceeds 4·k
}

// Simple benchmark (non‑formal) to ensure deterministic behaviour
static void benchmark_small() {
    // a 5‑vertex graph with a single C4 (0‑1‑2‑3) and an extra leaf 4
    std::vector<std::pair<int,int>> edges = {{0,1},{1,2},{2,3},{3,0},{0,4}};
    Graph g = build_graph(5, edges);
    bool reduced;
    Graph k = kernel_interval_editing(g, 1, reduced);
    assert(k.n == 4);      // leaf 4 removed, C4 kept
    assert(reduced);
}

int main() {
    test_empty_graph();
    test_isolated_vertices();
    test_single_c4();
    test_c4_with_extra_chord();
    test_two_disjoint_c4s();
    test_exceeding_bound();
    benchmark_small();

    std::cout << "All interval‑kernel unit tests passed.\n";
    return 0;
}
