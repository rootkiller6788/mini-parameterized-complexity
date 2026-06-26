#ifndef BRANCH_DECOMPOSITION_H
#define BRANCH_DECOMPOSITION_H
#include "bidimensionality.h"
#include "tree_decomposition.h"

/* ================================================================
 * L1: Branch Decomposition — Robertson & Seymour (1991)
 *
 * A branch decomposition of G=(V,E) is (T, μ) where:
 *   T is a ternary tree (internal nodes have degree 3)
 *   μ: leaves(T) → E(G) is a bijection
 *
 * For each edge e∈E(T), removing e partitions E(G) into A_e ∪ B_e.
 * mid(e) = V(A_e) ∩ V(B_e) (vertices incident to edges in both parts).
 * Width = max_e |mid(e)|.  Branchwidth bw(G) = min width.
 *
 * Key relation: bw(G) ≤ tw(G) + 1 ≤ ⌊3bw(G)/2⌋ (planar graphs).
 * ================================================================ */

/* ---------- Tree node for branch decomposition ---------- */
typedef struct {
    int id;
    int degree;            /* 1=leaf, 3=internal */
    int* neighbors;        /* neighbor node ids (1 for leaf, 3 for internal) */
    int mapped_edge;       /* for leaf: the edge index in E(G) */
} BNode;

/* ---------- Branch decomposition ---------- */
typedef struct {
    int n_nodes;           /* total nodes in T */
    int n_edges;           /* number of edges in original graph G */
    BNode* nodes;
    int** edge_endpoints;   /* edge_endpoints[e] = {u, v} */
    int root;              /* root node id */
    int width;             /* branchwidth */
} BranchDecomposition;

/* ---------- Carving decomposition (dual concept for vertex cuts) ---------- */
typedef struct {
    int n_nodes;
    int n_vertices;
    int** tree;
    int* leaf_vertex;      /* leaf to vertex mapping */
    int width;
} CarvingDecomposition;

/* ---------- Edge-cut data for DP on branch decomposition ---------- */
typedef struct {
    int* middle_set;       /* vertices in mid(e) */
    int mid_size;          /* |mid(e)| */
    int partition_a;       /* size of edge set A_e */
    int partition_b;       /* size of edge set B_e */
} EdgeCut;

/* ---------- Core API ---------- */

/* Construct branch decomposition from a graph */
BranchDecomposition* bd_create(const Graph* g);

/* Construct from tree decomposition (conversion) */
BranchDecomposition* bd_from_tree_decomposition(const TreeDecomposition* td);

/* Free branch decomposition */
void bd_free(BranchDecomposition* bd);

/* Compute branchwidth */
int bd_compute_width(BranchDecomposition* bd);

/* Compute mid(e) for a given tree edge */
EdgeCut* bd_compute_edge_cut(const BranchDecomposition* bd, int edge_id);

/* Verify branch decomposition validity */
int bd_verify(const BranchDecomposition* bd);

/* Get mid-set for a partition of edges */
int* bd_mid_set(const BranchDecomposition* bd, int* edge_subset, int subset_size,
                int* mid_size_out);

/* ---------- L5: DP on Branch Decomposition ---------- */

/* Vertex Cover DP on branch decomposition */
int bd_dp_vertex_cover(const BranchDecomposition* bd, int** solution);

/* Dominating Set DP on branch decomposition */
int bd_dp_dominating_set(const BranchDecomposition* bd, int** solution);

/* ---------- L4: Branchwidth bounds ---------- */

/* Robertson-Seymour relation: bw ≤ tw+1 ≤ floor(3bw/2) */
int bw_to_tw_upper_bound(int bw);
int tw_to_bw_upper_bound(int tw);

/* Branchwidth of a grid */
int bw_grid(int rows, int cols);

/* ---------- Carving decomposition API ---------- */
CarvingDecomposition* cd_create(const Graph* g);
void cd_free(CarvingDecomposition* cd);
int cd_compute_width(const CarvingDecomposition* cd);
int cd_to_bw_lower_bound(const CarvingDecomposition* cd);

#endif