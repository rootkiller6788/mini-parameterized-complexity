#ifndef ETH_PARAMS_H
#define ETH_PARAMS_H

/*
 * eth_params.h — Parameterized complexity theory under ETH
 *
 * Implements parameterized problem definitions, the W-hierarchy,
 * FPT algorithms and their ETH-based lower bounds.
 *
 * Reference: Downey & Fellows, "Parameterized Complexity" (1999).
 *            Flum & Grohe, "Parameterized Complexity Theory" (2006).
 *
 * Knowledge Coverage:
 *   L1 - FPT, W[1], W[2], parameterized problem definitions
 *   L2 - Fixed-parameter tractability, parameterized reductions
 *   L3 - Parameterized problem instances
 *   L4 - ETH ⇒ FPT ≠ W[1]; no 2^{o(k)} algorithm for k-Clique
 *   L5 - FPT algorithmic techniques (bounded search tree, kernelization)
 *   L6 - k-Clique, k-Vertex Cover, k-Dominating Set, k-Path
 */

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * L1: Parameterized problem definition
 * ------------------------------------------------------------------------- */

/**
 * A parameterized problem is a language L ⊆ Σ* × N.
 * Instance: (x, k) where x is the "classical" instance and k is the parameter.
 * Key question: can we solve it in f(k)·|x|^{O(1)} time?
 */
typedef struct {
    char*  name;           /* problem name */
    int    param;          /* parameter value k */
    void*  instance_data;  /* classical instance (opaque) */
    size_t instance_size;  /* |x| */
} ParamInstance;

/** W-hierarchy levels.
 *
 *  FPT ⊆ W[1] ⊆ W[2] ⊆ ... ⊆ W[t] ⊆ ... ⊆ W[P] ⊆ W[SAT] ⊆ W[P] ⊆ XP
 *
 *  ETH ⇒ FPT ≠ W[1] (parameterized analog of P ≠ NP).
 *
 *  W[1]: parameterized by solution size, characterized by k-Clique.
 *  W[2]: characterized by k-Dominating Set.
 *  W[t]: characterized by Weighted t-Normalized SAT.
 *  XP:   solvable in n^{f(k)} time (slicewise polynomial).
 *  para-NP: nondeterministic f(k)·n^{O(1)}.
 */
typedef enum {
    W_FPT,       /* fixed-parameter tractable: f(k)·n^{O(1)}     */
    W_1,         /* W[1]: k-Clique, k-Step Halting Problem       */
    W_2,         /* W[2]: k-Dominating Set                       */
    W_3,         /* W[3]: Weighted t-Normalized SAT, t=3         */
    W_t,         /* W[t] for t≥3                                 */
    W_SAT,       /* W[SAT]: Weighted SAT with bounded depth      */
    W_P,         /* W[P]: Weighted Circuit SAT                   */
    XP           /* n^{f(k)} (slicewise polynomial)              */
} WHierarchyLevel;

/* ---------------------------------------------------------------------------
 * L3: Canonical parameterized problems
 * ------------------------------------------------------------------------- */

/** Graph as adjacency matrix (dense) and adjacency list (sparse). */
typedef struct {
    int    n_vertices;
    bool** adj;            /* n×n adjacency matrix */
    int**  adj_list;       /* adjacency lists (variable length per vertex) */
    int*   degree;         /* degree of each vertex */
} Graph;

/** A parameterized problem instance with explicit solution requirement. */
typedef struct {
    ParamInstance    base;
    int              solution_size;   /* requested solution size (typically = k) */
    int*             solution;        /* candidate solution (output) */
    int              solution_len;    /* length of candidate solution */
} ParamProblem;

/* =========================================================================
 * Graph API
 * ========================================================================= */

Graph* graph_create(int n_vertices);
void   graph_free(Graph* g);
void   graph_add_edge(Graph* g, int u, int v);
bool   graph_has_edge(const Graph* g, int u, int v);
void   graph_print(const Graph* g, FILE* out);
Graph* graph_random_gnp(int n, double p);
Graph* graph_random_gnm(int n, int m);
int    graph_max_degree(const Graph* g);
Graph* graph_complement(const Graph* g);

/* =========================================================================
 * L5: FPT Algorithms (bounded search trees)
 * ========================================================================= */

/**
 * Bounded search tree for Vertex Cover.
 *
 * Theorem (Buss): Vertex Cover is in FPT with kernel size O(k^2).
 * This implements the depth-bounded search: pick an uncovered edge (u,v),
 * branch on including u or v in the cover. Depth ≤ k.
 *
 * Time: O(2^k · m).  Under ETH, the constant 2 cannot be improved to 2^{o(k)}.
 */
bool vertex_cover_fpt(Graph* g, int k, int* solution, int* sol_size);

/**
 * Bounded search tree for k-Clique.
 * Enumerate all k-subsets (brute force within a bounded search space).
 * Time: O(n^k) — but this is NOT FPT (the exponent depends on k).
 * Under ETH, no f(k)·n^{o(k)} algorithm exists for k-Clique.
 * This serves as the canonical W[1]-hard problem counterexample.
 */
bool kclique_brute_force(const Graph* g, int k, int* solution, int* sol_size);

/**
 * Kernelization for Vertex Cover: reduce to instance with ≤ 2k vertices.
 * Returns the kernelized graph (caller must free).
 *
 * Nemhauser-Trotter theorem: VC has a 2k-vertex kernel.
 * This is the historic origin of kernelization theory.
 */
Graph* vertex_cover_kernelize(const Graph* g, int k, int* new_k);

/**
 * Iterative compression for Feedback Vertex Set (FVS).
 * Given a graph and integer k, determine if ≤ k vertices can be removed
 * to make the graph acyclic.  FPT algorithm via iterative compression.
 * Time: O(5^k · n^{O(1)}).
 */
bool fvs_iterative_compression(Graph* g, int k);

/* =========================================================================
 * L4: ETH implications for the W-hierarchy
 * ========================================================================= */

/**
 * Determine the W-hierarchy level of a named parameterized problem.
 * Maps problem names to their known W[t]-completeness class.
 */
WHierarchyLevel wh_classify(const char* problem_name);

/**
 * Check if an FPT algorithm with complexity f(k)·n^c would violate ETH.
 * Under ETH, W[1]-hard problems have no FPT algorithm, so if the
 * problem is W[1]-hard, existence of FPT refutes ETH.
 */
bool eth_fpt_consistency(WHierarchyLevel level, double base, double exponent);

/**
 * Compute the ETH-optimal FPT constant for Vertex Cover.
 * The best possible base is the "vertex cover constant": min β such that
 * VC can be solved in O(β^k · n^{O(1)}).
 * Current best: β=1.2738 (Chen, Kanj, Xia 2010). ETH lower bounds: β≥1.
 */
double eth_vc_optimal_base(void);

/**
 * ETH-based lemma: k-CLIQUE parameterized by k is W[1]-complete.
 * Under ETH, k-CLIQUE requires n^{Ω(k)} time.
 * This function verifies the lower bound structure.
 */
bool eth_kclique_optimal(int n, int k, double claimed_time);

/**
 * Compute the ETH-derived parameterized lower bound for a problem.
 * Returns the minimum exponent that ETH predicts.
 */
double eth_param_lower_bound(WHierarchyLevel level, int n, int k);

/**
 * Print a comprehensive table of parameterized problems and their
 * ETH-based complexity status.
 */
void eth_print_param_table(void);

/**
 * For a given W[t] level, compute whether ETH collapses the hierarchy.
 * ETH ⇒ W[1] ≠ FPT, but does not necessarily imply W[2] ≠ W[1].
 * This function explores the consistency landscape.
 */
bool eth_w_hierarchy_consistent(void);

#endif /* ETH_PARAMS_H */
