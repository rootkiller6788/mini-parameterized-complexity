#ifndef PATHWIDTH_H
#define PATHWIDTH_H

#include "treewidth.h"
#include <stdbool.h>

/* ==============================================================
 * Pathwidth and Path Decompositions
 *
 * Reference: Robertson & Seymour (1983), "Graph Minors I: Pathwidth"
 *            Kinnersley (1992), "The Vertex Separation Number of a
 *              Graph Equals Its Path-Width"
 *            Ellis, Sudborough, Turner (1994), "The Vertex Separation
 *              and Search Number of a Graph"
 *
 * Core definition: A path decomposition of G is a tree decomposition
 * where the host tree T is a path.
 *
 * Key theorems:
 *   pw(G) = vs(G) (vertex separation number, Kinnersley 1992)
 *   pw(G) = ns(G) (node search number, Ellis et al. 1994)
 *   tw(G) ≤ pw(G) ≤ tw(G) · O(log n) (Korach & Solel 1993)
 *   Computing pw(G) is NP-complete (Kashiwabara & Fujisawa 1979)
 * ============================================================== */

/* ============================================================
 * L1: Definitions — Path Node and Path Decomposition
 *
 * A path decomposition of G = (V,E) is a sequence (X_1, ..., X_r)
 * of subsets of V satisfying:
 *   (P1) ∪_i X_i = V
 *   (P2) ∀uv∈E, ∃i: u,v∈X_i
 *   (P3) ∀v∈V, {i: v∈X_i} is a contiguous interval
 *
 * Pathwidth pw(G) = min (max_i |X_i| - 1).
 * ============================================================ */
typedef struct PathNode {
    int id;
    int* bag;
    int bag_size;
    struct PathNode* prev;    /* Previous node in the path */
    struct PathNode* next;    /* Next node in the path */
} PathNode;

typedef struct {
    PathNode* head;           /* First node in the path */
    PathNode* tail;           /* Last node in the path */
    int num_nodes;
    int width;
    int n_vertices;
} PathDecomposition;

/* ============================================================
 * L2: Relationships Between Width Parameters
 *
 * For any graph G:
 *   tw(G) ≤ pw(G)                                 (trivial)
 *   pw(G) ≤ tw(G) · (log_2 n + 1)                (Korach-Solel 1993)
 *   pw(G) = min{ tw(H) : H is an interval supergraph of G }
 * ============================================================ */

/* Convert path decomposition to equivalent tree decomposition.
 * O(N) where N = number of path nodes.
 * Theorem: Any path decomposition is a tree decomposition (path ⊂ tree). */
TreeDecomposition* pd_to_td(const PathDecomposition* pd);

/* Convert tree decomposition to path decomposition (if tree is a path).
 * Returns NULL if the host tree is not a path. O(N). */
PathDecomposition* td_to_pd(const TreeDecomposition* td);

/* ============================================================
 * L1: Path Decomposition Construction & Operations
 * ============================================================ */

/* Create empty path decomposition. O(1). */
PathDecomposition* pd_create(void);

/* Free path decomposition. O(N). */
void pd_free(PathDecomposition* pd);

/* Add node at end of path. O(bag_size log bag_size) for sorting. */
PathNode* pd_add_node(PathDecomposition* pd, int* bag, int bag_size);

/* Compute width of path decomposition. O(N). */
int pd_get_width(const PathDecomposition* pd);

/* Print path decomposition. O(N). */
void pd_print(const PathDecomposition* pd);

/* Verify pd is a valid path decomposition of g. O(n·N). */
bool pd_verify(const TWGraph* g, const PathDecomposition* pd);

/* Convert path decomposition to a nice path decomposition.
 * Nice path: each node differs from its predecessor by exactly
 * one vertex (introduce or forget). O(w·N). */
PathDecomposition* pd_make_nice(const PathDecomposition* pd);

/* ============================================================
 * L5: Pathwidth Computation
 * ============================================================ */

/* Upper bound via interval graph completion.
 * pw(G) ≤ minimum max-clique-size over all interval supergraphs.
 * Uses greedy intervalization heuristic. O(n³). */
int pw_ub_interval_completion(const TWGraph* g);

/* Upper bound via min-degree elimination ordering.
 * pw(G) ≤ elimination width of any ordering. O(n²). */
int pw_ub_min_degree(const TWGraph* g);

/* Lower bound: pw(G) ≥ max_clique(G) - 1. O(n²). */
int pw_lb_max_clique(const TWGraph* g);

/* Lower bound via vertex separation: pw(G) ≥ vs(G).
 * Computes the vertex separation number via O(2^n) DP. O(2^n · n²). */
int pw_exact_small(const TWGraph* g);

/* Construct path decomposition of given width (if exists).
 * Uses search over all possible path layouts. O(n^{w+2}).
 * Returns NULL if pw(G) > target_width. */
PathDecomposition* pw_compute_decomposition(const TWGraph* g, int target_width);

/* ============================================================
 * L5: Vertex Separation Number
 *
 * Kinnersley's Theorem (1992): pw(G) = vs(G).
 * A layout π: V→{1..n} has vertex separation
 *   vs(π) = max_{1≤i≤n} |{u : π(u) ≤ i < π(v) for some neighbor v of u}|
 * pw(G) = min_π vs(π).
 * ============================================================ */

/* Compute vertex separation number of a given layout. O(n+m). */
int vs_of_layout(const TWGraph* g, const int* layout);

/* Compute min vertex separation via Held-Karp DP. O(2^n · n²). */
int vs_optimal(const TWGraph* g);

/* Pathwidth equals vertex separation number (Kinnersley 1992).
 * This function computes both and verifies equality on small graphs. O(2^n·n²). */
void pw_vs_equivalence_check(const TWGraph* g, int* pw_out, int* vs_out);

/* ============================================================
 * L8: Interval Graph Recognition & Pathwidth
 *
 * A graph G is an interval graph iff pw(G) ≤ 1? No — interval graphs
 * have pathwidth equal to their maximum clique size minus 1.
 * Interval graphs = graphs with pw(G) = ω(G) - 1.
 *
 * Gilmore & Hoffman (1964): G is interval iff its maximal cliques
 * can be linearly ordered so that each vertex's cliques are consecutive.
 * ============================================================ */

/* Check if g is an interval graph. O(n+m). */
bool pw_graph_is_interval(const TWGraph* g);

/* For an interval graph, compute its pathwidth (= ω-1). O(n+m). */
int pw_of_interval_graph(const TWGraph* g);

void pw_print_info(void);

#endif /* PATHWIDTH_H */

/* L5: Additional pathwidth utilities */
int pw_lb_min_degree(const TWGraph* g);
void pd_print_detailed(const PathDecomposition* pd);

/* L8: Research directions */
void pw_print_frontiers(void);
