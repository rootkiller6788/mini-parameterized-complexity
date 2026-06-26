#ifndef TW_GRAPH_UTILS_H
#define TW_GRAPH_UTILS_H

#include "treewidth.h"
#include <stdbool.h>

/* ==============================================================
 * Graph Utilities for Treewidth/Pathwidth Computation
 *
 * Graph generation, property testing, and decomposition helpers.
 * ============================================================== */

/* === L6: Graph Generation === */

/* Create random graph with n vertices and edge probability p (0.0-1.0).
 * Erdos-Renyi G(n,p) model. O(n^2). */
TWGraph* twg_create_random(int n, double p);

/* Create a tree on n vertices (connected, n-1 edges). O(n). */
TWGraph* twg_create_tree(int n);

/* Create an n x m grid graph (vertex (i,j) connected to (i+/-1,j) and (i,j+/-1)).
 * Total vertices = n*m. O(n*m). */
TWGraph* twg_create_grid(int rows, int cols);

/* Create complete graph K_n. O(n^2). */
TWGraph* twg_create_complete(int n);

/* Create cycle graph C_n. O(n). */
TWGraph* twg_create_cycle(int n);

/* Create path graph P_n. O(n). */
TWGraph* twg_create_path(int n);

/* Create complete bipartite graph K_{a,b}. O(a*b + (a+b)^2). */
TWGraph* twg_create_complete_bipartite(int a, int b);

/* Create graph from edge list. edges[i][0]-edges[i][1] are edges. O(m). */
TWGraph* twg_create_from_edges(int n, int* edges_u, int* edges_v, int m);

/* === L2: Graph Properties === */

/* Check if graph is connected. DFS-based. O(n+m). */
bool twg_is_connected(const TWGraph* g);

/* Check if graph is chordal (triangulated).
 * Every cycle of length >= 4 has a chord.
 * Uses Maximum Cardinality Search + verification. O(n+m). */
bool twg_is_chordal(const TWGraph* g);

/* Compute the maximum clique number omega(G).
 * For chordal graphs: exact. For general: greedy lower bound. O(n^2). */
int twg_max_clique_lower(const TWGraph* g);

/* Compute the degeneracy of the graph (min max degree of subgraph).
 * d(G) = min_H?G max_{v?H} deg_H(v). O(n+m). */
int twg_degeneracy(const TWGraph* g);

/* Check if graph is bipartite. BFS-based. O(n+m). */
bool twg_is_bipartite(const TWGraph* g);

/* =============================================================
 * L3: Graph Operations
 * ============================================================= */

/* Create induced subgraph on vertex subset.
 * included[i]=true means vertex i is included. O(n^2). */
TWGraph* twg_induced_subgraph(const TWGraph* g, const bool* included);

/* Contract edge (u,v). Merges v into u.
 * Returns new graph (caller frees). O(n^2). */
TWGraph* twg_contract_edge(const TWGraph* g, int u, int v);

/* Compute complement graph. Edge uv in complement iff uv not in g. O(n^2). */
TWGraph* twg_complement(const TWGraph* g);

/* Compute line graph L(G). Vertices = edges of G, edges share endpoint.
 * O(m^2) worst case. */
TWGraph* twg_line_graph(const TWGraph* g);

/* =============================================================
 * L5: Graph Decomposition Helpers
 * ============================================================= */

/* Compute a perfect elimination ordering for chordal graphs using MCS.
 * Returns ordering array of length n (caller frees) or NULL if not chordal.
 * Complexity: O(n+m). */
int* twg_perfect_elimination_ordering(const TWGraph* g);

/* Build tree decomposition for a chordal graph from its maximal cliques.
 * Each maximal clique becomes a bag; connect cliques sharing vertices
 * in a tree structure (clique tree). Complexity: O(n * m). */
TreeDecomposition* twg_chordal_to_treewidth(const TWGraph* g);

/* Build tree decomposition for a tree (tw=1).
 * Root at vertex 0; each bag contains a vertex and its parent. O(n). */
TreeDecomposition* twg_tree_to_decomposition(const TWGraph* g);

/* Compute connected components. Returns array comp_ids of length n.
 * O(n+m). */
int twg_connected_components(const TWGraph* g, int* comp_ids);

void tw_graph_utils_print_info(void);

#endif /* TW_GRAPH_UTILS_H */

/* L6: Additional graph generators */
TWGraph* twg_create_wheel(int n);
TWGraph* twg_create_petersen(void);

/* L3: Edge subdivision (preserves treewidth) */
TWGraph* twg_subdivide_edge(const TWGraph* g, int u, int v);

/* L2: Triangle-free test */
bool twg_is_triangle_free(const TWGraph* g);

/* L2: Graph diameter via sampled BFS */
int twg_diameter(const TWGraph* g);
