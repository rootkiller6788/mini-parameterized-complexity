#ifndef TREEWIDTH_H
#define TREEWIDTH_H

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>

/* ==============================================================
 * mini-treewidth-pathwidth: Parameterized Complexity via Treewidth
 *
 * Reference: Downey & Fellows (1999), "Parameterized Complexity"
 *            Robertson & Seymour (1984-2004), Graph Minors I-XXIII
 *            Bodlaender (1996), "A Linear-Time Algorithm for Finding
 *              Tree-Decompositions of Small Treewidth"
 *            Kloks (1994), "Treewidth: Computations and Approximations"
 *            Courcelle (1990), "The Monadic Second-Order Logic of Graphs"
 *
 * Core Theorem (Robertson-Seymour): The class of graphs of treewidth ≤ k
 * is closed under taking minors, and treewidth is FPT in k.
 *
 * NP-Completeness (Arnborg-Corneil-Proskurowski, 1987):
 *   Deciding tw(G) ≤ k is NP-complete for arbitrary k.
 *
 * Bodlaender's Theorem (1996): For fixed k, deciding tw(G) ≤ k
 * and finding a width-k decomposition is O(f(k) · n).
 * ============================================================== */

/* ============================================================
 * L1: Definitions — Node Types for Nice Tree Decompositions
 *
 * A nice tree decomposition (Kloks, 1994) restricts node types
 * to simplify dynamic programming. Any tree decomposition can
 * be converted to a nice one with the same width and O(w·n) nodes.
 * ============================================================ */
typedef enum {
    TD_LEAF,        /* Leaf: |bag| = 1, no children */
    TD_INTRODUCE,   /* Introduce v: bag = child.bag ∪ {v} */
    TD_FORGET,      /* Forget v: bag = child.bag \ {v} */
    TD_JOIN         /* Join: bag = child1.bag = child2.bag */
} TDNodeType;

/* ============================================================
 * L1: Definitions — Tree Decomposition Node
 *
 * Bag X_t ⊆ V(G). A tree decomposition (T, {X_t}) satisfies:
 *   (T1) ∪_t X_t = V(G)     — every vertex appears
 *   (T2) ∀uv∈E, ∃t: u,v∈X_t — every edge is covered
 *   (T3) ∀v∈V, {t: v∈X_t} is connected in T — running intersection
 *
 * Width = max_t |X_t| - 1. Treewidth tw(G) = minimum width.
 * ============================================================ */
typedef struct TDNode {
    int id;
    TDNodeType type;
    int* bag;              /* Sorted vertex indices, |bag| ≤ tw+1 */
    int bag_size;
    int introduced;        /* For INTRODUCE: vertex being added */
    int forgotten;         /* For FORGET: vertex being removed */
    struct TDNode** children;
    int num_children;
    int max_children;
    struct TDNode* parent;
    int subtree_size;
    /* DP table: one entry per subset of the bag (2^{bag_size}) */
    int* dp_table;
    int dp_table_size;
} TDNode;

/* ============================================================
 * L1: Definitions — Tree Decomposition
 *
 * The width is max_{t∈T} (|X_t| - 1). The treewidth of G is the
 * minimum width over all tree decompositions of G.
 * ============================================================ */
typedef struct {
    TDNode* root;
    TDNode** all_nodes;
    int num_nodes;
    int max_nodes;
    int width;
    int n_vertices;
    bool is_nice;
} TreeDecomposition;

/* ============================================================
 * L1: Definitions — Graph Representation
 *
 * Dense adjacency matrix + adjacency lists for efficient
 * neighbor iteration and O(1) edge existence queries.
 * ============================================================ */
typedef struct {
    int n;                   /* |V| */
    int m;                   /* |E| */
    int** adj;               /* adj[u][v] = 1 if edge uv exists */
    int* degrees;
    int* adj_list_sizes;
    int** adj_lists;
    char** label;            /* Optional: vertex labels */
    bool labeled;
} TWGraph;

/* ============================================================
 * L1: Graph Operations
 * ============================================================ */

/* Create graph with n vertices. O(n²) memory, O(n²) time. */
TWGraph* twg_create(int n);

/* Free graph memory. O(n²). */
void twg_free(TWGraph* g);

/* Add undirected edge uv. O(1) amortized. */
void twg_add_edge(TWGraph* g, int u, int v);

/* Check if edge uv exists. O(1). */
bool twg_has_edge(const TWGraph* g, int u, int v);

/* Copy neighbors of v into buf. Returns number of neighbors. O(d(v)). */
int twg_get_neighbors(const TWGraph* g, int v, int* buf, int buf_size);

/* Deep copy of graph. O(n²). */
TWGraph* twg_clone(const TWGraph* g);

/* Print graph summary. O(1). */
void twg_print_summary(const TWGraph* g);

/* ============================================================
 * L1: Tree Decomposition Operations
 * ============================================================ */

TreeDecomposition* td_create(void);

/* Free tree decomposition recursively. O(N) where N=num_nodes. */
void td_free(TreeDecomposition* td);

/* Get width of decomposition. O(1). */
int td_get_width(const TreeDecomposition* td);

/* Print tree decomposition structure to stdout. O(N). */
void td_print(const TreeDecomposition* td);

/* Print detailed tree (parent-child + bags) for debugging. O(N). */
void td_print_detailed(const TreeDecomposition* td);

/* Create a node with given bag (vertices sorted on creation). O(b·log b). */
TDNode* td_create_node(TreeDecomposition* td, int* bag, int bag_size, TDNodeType type);

/* Attach child to parent. O(1) amortized. */
void td_add_child(TDNode* parent, TDNode* child);

/* ============================================================
 * L5: Verification Algorithm
 *
 * Verifies all three tree decomposition axioms for a given graph.
 * Reference: Kloks (1994), §2.2 Certification Algorithm
 * ============================================================ */

/* Return true iff td is a valid tree decomposition of g. O(n·N). */
bool td_verify(const TWGraph* g, const TreeDecomposition* td);

/* ============================================================
 * L5: Nice Tree Decomposition Conversion
 *
 * Theorem (Kloks 1994): Every tree decomposition of width w and m
 * nodes can be transformed into a nice tree decomposition of width
 * at most w with at most O(w·|V|) nodes in O(w²·m) time.
 *
 * This is the key preprocessing step that enables clean DP.
 * ============================================================ */

/* Convert td to a nice tree decomposition. O(w²·N). */
TreeDecomposition* td_make_nice(const TreeDecomposition* td);

/* Check if decomposition satisfies nice properties. O(N). */
bool td_is_nice(const TreeDecomposition* td);

/* ============================================================
 * L5: Upper Bounds — Elimination Ordering Heuristics
 *
 * Computing treewidth is NP-complete (Arnborg et al. 1987).
 * Upper bounds produce feasible decompositions via elimination
 * orderings, which correspond to chordal completions.
 *
 * Key insight: tw(G) ≤ k iff G is a subgraph of a chordal graph
 * with maximum clique size ≤ k+1. Elimination orderings construct
 * chordal completions greedily.
 * ============================================================ */

/* Min-degree heuristic (Robertson-Seymour 1986).
 * Greedily eliminate minimum-degree vertex, connecting neighbors.
 * The elimination width is an upper bound on treewidth.
 * Theorem: If a graph has treewidth ≤ k, min-degree on it gives ≤ O(k log n).
 * Complexity: O(n²). */
int tw_ub_min_degree(const TWGraph* g);

/* Min-fill heuristic. Eliminate vertex requiring fewest fill edges.
 * Often gives better bounds than min-degree for sparse graphs.
 * Complexity: O(n³). */
int tw_ub_min_fill(const TWGraph* g);

/* Maximum Cardinality Search (Tarjan-Yannakakis 1984).
 * For chordal graphs, MCS produces a perfect elimination ordering.
 * Complexity: O(n+m). */
int tw_ub_mcs(const TWGraph* g);

/* Lexicographic BFS (Rose-Tarjan-Lueker 1976).
 * Produces a perfect elimination ordering for chordal graphs.
 * Complexity: O(n+m). */
int tw_ub_lexbfs(const TWGraph* g);

/* ============================================================
 * L5: Lower Bounds
 * ============================================================ */

/* Min-degree: tw(G) ≥ min_v deg(v). Proof: leaf bag argument.
 * Complexity: O(n). */
int tw_lb_min_degree(const TWGraph* g);

/* Max clique: tw(G) ≥ ω(G) - 1. Helly-property argument.
 * Complexity: O(n²) using greedy clique detection. */
int tw_lb_max_clique(const TWGraph* g);

/* Diameter-based bound (Bodlaender 1993).
 * tw(G) ≥ (longest shortest path length) / 2 for some constructions.
 * Uses BFS from each vertex. Complexity: O(n·(n+m)). */
int tw_lb_diameter(const TWGraph* g);

/* ============================================================
 * L5: Exact Treewidth Computation
 * ============================================================ */

/* Exact via exhaustive elimination search. For n≤15.
 * DP over subsets: f[S] = minimum elimination width for induced
 * subgraph on S. Complexity: O(2^n · n²). */
int tw_exact_bruteforce(const TWGraph* g);

/* Exact via chordal completion search using potential maximal cliques.
 * Reference: Fomin-Kratsch-Todinca-Villanger (2008).
 * Checks if tw(G) ≤ target_width. Complexity: O*(1.7549^n). */
int tw_exact_pmc(const TWGraph* g, int target_width);

/* Construct a tree decomposition of given width (if exists).
 * Returns NULL if tw(G) > target_width.
 * Complexity: O(n^{target_width+2}). */
TreeDecomposition* tw_compute_decomposition(const TWGraph* g, int target_width);

/* ============================================================
 * L8: FPT Algorithm — Bodlaender 1996
 *
 * "A Linear-Time Algorithm for Finding Tree-Decompositions of
 * Small Treewidth." The first proof that treewidth is FPT.
 * Complexity: O(2^{O(k³)} · |V|) time, O(2^{O(k²)} · |V|) space.
 *
 * This implementation uses the improved algorithm.
 * ============================================================ */

/* Decide if tw(G) ≤ k and optionally produce decomposition.
 * Returns decomposition (caller frees) or NULL if tw(G) > k.
 * k must be small (≤8) in practice unless compiled with optimizations. */
TreeDecomposition* tw_bodlaender_fpt(const TWGraph* g, int k);

/* ============================================================
 * L2: Special-Graph Treewidth
 * ============================================================ */

int tw_of_tree(int n);                /* tw(tree) = 1, O(1) */
int tw_of_cycle(int n);               /* tw(C_n) = 2, n≥3, O(1) */
int tw_of_grid(int rows, int cols);   /* tw(grid) = min(rows,cols), O(1) */
int tw_of_complete(int n);            /* tw(K_n) = n-1, O(1) */
int tw_of_bipartite_complete(int a, int b); /* tw(K_{a,b}) = min(a,b) */
int tw_of_path(int n);                /* tw(P_n) = 1, O(1) */

/* ============================================================
 * L1: Information
 * ============================================================ */
void tw_print_info(void);

/* ============================================================
 * L3: Mathematical Structure — State Encoding for DP
 *
 * For DP on a bag of size b, we encode subsets as bitmasks:
 *   mask ∈ [0, 2^b - 1]
 *   vertex bag[i] is in subset iff (mask >> i) & 1
 * ============================================================ */

/* Encode subset of bag vertices as bitmask. O(b). */
int tw_subset_encode(const int* bag_indices, int subset_size,
                     const int* bag, int bag_size);

/* Decode bitmask to vertex subset list. O(b). */
int tw_subset_decode(int mask, const int* bag, int bag_size,
                     int* subset_out, int subset_cap);

/* Check if two masks are compatible across a join node.
 * Compatibility: same vertices selected in both subtrees. */
bool tw_masks_join_compatible(int mask1, int mask2);

#endif /* TREEWIDTH_H */
/* L8: Bidimensionality functions */
int tw_bidimensional_grid_minor_size(const TWGraph* g);
int tw_bidimensional_vertex_cover_planar(const TWGraph* g, int k);
int tw_bidimensional_dominating_set_planar(const TWGraph* g, int k);
int tw_bidimensional_feedback_vertex_set_planar(const TWGraph* g, int k);
void tw_bidimensional_print_info(void);
void tw_bidimensional_print_examples(void);
void tw_bidimensional_print_frontiers(void);

/* L5: Kernelization for vertex cover */
int tw_kernel_buss_vertex_cover(const TWGraph* g, int k);
int tw_kernel_solve_vertex_cover(const TWGraph* g, int k);
void tw_kernel_print_info(void);
