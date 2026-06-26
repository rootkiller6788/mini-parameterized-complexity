#ifndef KERNEL_GRAPH_H
#define KERNEL_GRAPH_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "kernelization.h"

/* ============================================================================
 * L3: Mathematical Structures for Kernelization
 * ============================================================================
 * Kernelization algorithms operate on various graph-like structures.
 * This header defines hypergraphs (for d-Hitting Set), bipartite graphs
 * (for Crown decomposition), and other auxiliary structures.
 *
 * Reference: Cygan et al. (2015), "Parameterized Algorithms", Ch.2
 *            Downey & Fellows (1999), "Parameterized Complexity"
 * ============================================================================ */

/* --------------- L3: Hypergraph (for d-Hitting Set kernelization) ---------- */
/* A hypergraph H = (V, E) where each hyperedge e in E is a subset of V.
   For d-Hitting Set, |e| <= d for all e in E. */
#define MAX_HYPEREDGE_SIZE 16

typedef struct {
    int    universe_size;       /* |V| number of elements                   */
    int    num_edges;           /* |E| number of hyperedges used            */
    int    max_edges_alloc;     /* max_edges: total allocated edge slots    */
    int    max_edge_size;       /* d max size of any hyperedge              */
    int**  edges;               /* edges[e][0] = |e|, then elements         */
    int*   element_freq;        /* how many edges contain each element      */
    bool*  element_hit;         /* element selected in hitting set          */
} Hypergraph;

Hypergraph* hg_create(int universe, int max_edges, int max_size);
void hg_free(Hypergraph* hg);
int  hg_add_edge(Hypergraph* hg, int* elements, int size);
void hg_compute_frequencies(Hypergraph* hg);
bool hg_contains_edge(const Hypergraph* hg, const int* elements, int size);
void hg_print(const Hypergraph* hg);
int  hg_hit_count(const Hypergraph* hg);
bool hg_is_hit(const Hypergraph* hg, const int* hitting_set, int hs_size);

/* Sunflower detection in hypergraphs.
   A SUNFLOWER with core C and petals P1,...,Ps satisfies:
   Pi intersect Pj = C for all i != j.
   Sunflower Lemma (Erdos-Rado 1960): If hypergraph has more than
   s!(d-1)^s edges, it contains a sunflower of size > s. */
typedef struct {
    int*   core;                /* intersection of all petals              */
    int    core_size;           /* |C|                                     */
    int**  petals;              /* array of petals (each is a hyperedge)   */
    int    num_petals;          /* number of petals found                  */
    bool   found;               /* was a sunflower found?                  */
} Sunflower;

/* ---- L3: Bipartite Graph (for Crown Decomposition) ---- */
typedef struct {
    int    left_size;           /* |L|                                     */
    int    right_size;          /* |R|                                     */
    int    total_vertices;      /* |L| + |R|                               */
    int**  adj;                 /* adj[l][r] = 1 if edge exists            */
    int*   left_degree;         /* degree of each left vertex              */
    int*   right_degree;        /* degree of each right vertex             */
} BipartiteGraph;

BipartiteGraph* bg_create(int left, int right);
void bg_free(BipartiteGraph* bg);
void bg_add_edge(BipartiteGraph* bg, int l, int r);
void bg_compute_degrees(BipartiteGraph* bg);

/* Hopcroft-Karp maximum matching for bipartite graphs.
   Returns: size of maximum matching, matchL[l] = matched right vertex. */
int  bg_max_matching(BipartiteGraph* bg, int* matchL, int* matchR);
/* Konig's Theorem: In bipartite graphs, max matching = min vertex cover. */
int  bg_min_vertex_cover(BipartiteGraph* bg, int* coverL, int* coverR);
/* Find a crown decomposition (head H, crown C) from bipartite
   representation. Returns true if found. */
bool bg_find_crown(BipartiteGraph* bg, int* head_size, int** head_set,
                   int* crown_size, int** crown_set);

/* ---- L3: Matching Structures ---- */
/* Maximal matching critical for kernelization:
   if |maximal_matching| > k, VC instance is NO. */
typedef struct {
    int    size;                /* number of matched edges                */
    int*   match;               /* match[v] = matched neighbor or -1       */
    bool*  matched;             /* is vertex matched?                      */
} Matching;

/* KernelGraph is defined in kernelization.h (included above) */

Matching* match_greedy(const KernelGraph* g);
Matching* match_maximal_approx(const KernelGraph* g);
void match_free(Matching* m);
void match_print(const Matching* m);

/* ---- L3: Kernel Graph Operations ---- */
KernelGraph* kg_induced_subgraph(const KernelGraph* g, const int* vertices, int nv);
int  kg_find_vertex_by_label(const KernelGraph* g, int label);
void kg_merge_vertices(KernelGraph* g, int u, int v);
void kg_contract_edge(KernelGraph* g, int u, int v);
bool kg_has_triangle(const KernelGraph* g);
int  kg_twin_count(const KernelGraph* g);

#endif /* KERNEL_GRAPH_H */
