#ifndef BAKER_TECHNIQUE_H
#define BAKER_TECHNIQUE_H
#include "bidimensionality.h"
#include "tree_decomposition.h"

/* ================================================================
 * L5: Baker's Technique — Baker (1994), J. ACM 41(1):153–180
 *
 * EPTAS for planar graph problems via layering:
 *   1. BFS from arbitrary root to get layers L_0, ..., L_d
 *   2. For shift i=0..(ell-1): delete layers j≡i (mod ell)
 *   3. Remaining components span ≤ ell layers → treewidth ≤ 3ell-1
 *   4. Solve optimally on each component (DP on tree decomposition)
 *   5. Return best solution over all shifts
 *
 * Gives (1+ε)-approximation in O(2^{O(1/ε)} · n^{O(1)}) time.
 * ================================================================ */

/* ---------- BFS layer structure ---------- */
typedef struct {
    int n;                 /* number of vertices */
    int n_layers;          /* number of distinct BFS layers */
    int* layer;            /* layer[v] = BFS layer index of vertex v */
    int* layer_size;       /* layer_size[i] = number of vertices in layer i */
    int** layer_vertices;  /* layer_vertices[i] = array of vertices in layer i */
    int max_layer;         /* maximum layer index (depth of BFS tree) */
} BFSLayers;

/* ---------- Baker technique configuration ---------- */
typedef struct {
    double epsilon;        /* desired approximation ratio (1+ε) */
    int ell;               /* number of shifts = ceil(1/ε) */
    int shift;             /* current shift (0 ≤ shift < ell) */
    int best_cost;         /* cost of best solution found */
    int* best_solution;    /* best solution vertex assignment */
    int n_vertices;        /* number of vertices in graph */
} BakerConfig;

/* ---------- Subgraph after layer removal ---------- */
typedef struct {
    int n_components;      /* number of connected components */
    Graph** components;    /* individual components */
    int* component_id;     /* which component each original vertex belongs to */
    TreeDecomposition** tds; /* tree decomposition for each component */
} BakerSubgraph;

/* ================================================================
 * Core API
 * ================================================================ */

/* BFS layering from a start vertex */
BFSLayers* baker_bfs_layers(const Graph* g, int start);

/* Free BFS layers */
void baker_bfs_free(BFSLayers* bl);

/* Baker technique: decompose graph by removing layers modulo ell.
 * Returns the subgraph of components that remain. */
BakerSubgraph* baker_decompose(const Graph* g, const BFSLayers* bl,
                                int ell, int shift);

/* Free Baker subgraph */
void baker_subgraph_free(BakerSubgraph* bs);

/* Solve Vertex Cover on each component in the Baker subgraph
 * by DP on its tree decomposition. Returns total cost. */
int baker_solve_vc_components(BakerSubgraph* bs, int** solution);

/* Solve Dominating Set on each component */
int baker_solve_ds_components(BakerSubgraph* bs, int** solution);

/* Solve Independent Set on each component */
int baker_solve_is_components(BakerSubgraph* bs, int** solution);

/* ---------- Full EPTAS algorithms (L5) ---------- */

/* Baker EPTAS for Vertex Cover on planar graphs.
 * Returns (1+ε)-approximate minimum vertex cover. */
int baker_eptas_vertex_cover(const Graph* g, double epsilon, int** solution);

/* Baker EPTAS for Dominating Set on planar graphs.
 * Returns (1+ε)-approximate minimum dominating set. */
int baker_eptas_dominating_set(const Graph* g, double epsilon, int** solution);

/* Baker EPTAS for Independent Set on planar graphs.
 * Returns (1+ε)-approximate maximum independent set size. */
int baker_eptas_independent_set(const Graph* g, double epsilon, int** solution);

/* Compute the approximation guarantee for a given ε */
double baker_approximation_ratio(double epsilon);

/* Compute the running time bound for a given ε and n */
double baker_time_bound(double epsilon, int n);

#endif