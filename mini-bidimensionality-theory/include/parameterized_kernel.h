#ifndef PARAMETERIZED_KERNEL_H
#define PARAMETERIZED_KERNEL_H
#include "bidimensionality.h"

/* ================================================================
 * L6: Kernelization for Bidimensional Problems on Planar Graphs
 *
 * A kernelization is a polynomial-time reduction from (I, k) to (I', k')
 * where |I'| ≤ f(k). A linear kernel has |I'| = O(k).
 *
 * Meta-kernelization theorem (Bodlaender, Fomin, Lokshtanov, Penninkx,
 *   Saurabh, Thilikos 2009): Every bidimensional problem with a finite
 *   integer index (FII) admits a linear kernel on planar graphs.
 * ================================================================ */

/* ---------- Reduction rule descriptor ---------- */
typedef enum {
    RULE_DEGREE_ONE,         /* pendant vertex removal */
    RULE_DEGREE_TWO_FOLDING, /* fold degree-2 vertices */
    RULE_HIGH_DEGREE,        /* high-degree vertex must be in solution */
    RULE_CROWN_REDUCTION,    /* crown decomposition reduction */
    RULE_NEMHAUSER_TROTTER,  /* Nemhauser-Trotter LP reduction */
    RULE_DOMINATION,         /* domination-based reduction */
    RULE_BICONNECTED,        /* biconnected component reduction */
    RULE_CLEAN               /* cleanup/trivial rules */
} ReductionRule;

/* ---------- Single application of a reduction rule ---------- */
typedef struct {
    ReductionRule rule;
    int vertex;             /* affected vertex */
    int param_change;       /* change in parameter k */
    int vertices_removed;   /* number of vertices removed from graph */
    int fixed_decision;     /* 0/1/-1: forced solution decision for this vertex */
} ReductionStep;

/* ---------- Kernel result ---------- */
typedef struct {
    Graph* kernel;          /* the reduced graph (kernel) */
    int original_n;         /* original |V| */
    int kernel_n;           /* kernel |V| */
    int original_k;         /* original parameter */
    int kernel_k;           /* kernel parameter */
    int n_steps;            /* number of reduction steps applied */
    ReductionStep* steps;   /* sequence of reductions */
    int kernelizable;       /* 1 if kernelization completed successfully */
} KernelResult;

/* ---------- Crown decomposition ---------- */
typedef struct {
    int* head;              /* head set (crown) */
    int head_size;
    int* crown;             /* crown set */
    int crown_size;
    int head_cover;         /* all edges from crown go to head */
} CrownDecomposition;

/* ================================================================
 * Core API
 * ================================================================ */

/* Compute a linear kernel for Vertex Cover on planar graphs */
KernelResult* pk_vertex_cover_kernel(Graph* g, int k);

/* Compute a linear kernel for Dominating Set on planar graphs */
KernelResult* pk_dominating_set_kernel(Graph* g, int k);

/* Compute a linear kernel for Feedback Vertex Set on planar graphs */
KernelResult* pk_fvs_kernel(Graph* g, int k);

/* Compute a kernel for any bidimensional problem (meta-kernelization) */
KernelResult* pk_bidimensional_kernel(Graph* g, BidimProblem p, int k);

/* Free kernel result */
void pk_free_kernel(KernelResult* kr);

/* ---------- Individual reduction rules (L5) ---------- */

/* Rule 1: Remove isolated vertices (nothing adjacent → irrelevant) */
int pk_reduce_isolated_vertices(Graph* g, int k, int** solution);

/* Rule 2: Degree-1 folding for Vertex Cover */
int pk_reduce_degree_one_vc(Graph* g, int k, int** solution);

/* Rule 3: Degree-2 folding for Vertex Cover on planar graphs */
int pk_reduce_degree_two_vc(Graph* g, int k, int** solution);

/* Rule 4: High-degree rule — vertex of degree > k must be in VC */
int pk_reduce_high_degree_vc(Graph* g, int k, int** solution);

/* Rule 5: Crown reduction for Vertex Cover */
int pk_reduce_crown_vc(Graph* g, int k, int** solution);

/* Crown decomposition finder */
CrownDecomposition* pk_find_crown(const Graph* g);

/* Free crown decomposition */
void pk_free_crown(CrownDecomposition* cd);

/* ---------- Kernel size bounds (L4: Theorems) ---------- */

/* Vertex Cover linear kernel: kernel of size ≤ 2k on planar graphs */
int pk_vc_kernel_size_planar(int k);

/* Dominating Set linear kernel: kernel of size ≤ c·k on planar graphs */
int pk_ds_kernel_size_planar(int k);

/* FVS linear kernel: kernel of size ≤ O(k) on planar graphs */
int pk_fvs_kernel_size_planar(int k);

/* General bidimensional kernel bound (meta-theorem) */
int pk_bidimensional_kernel_bound(BidimProblem p, int k);

/* ---------- L3: Nemhauser-Trotter LP-based kernel ---------- */

/* Solve the VC LP relaxation and get a (2k, 2k) kernel */
KernelResult* pk_nemhauser_trotter_kernel(Graph* g);

/* ---------- L8: Kernelization lower bounds ---------- */

/* Assuming NP ⊈ coNP/poly, Vertex Cover has no kernel of size O(k^{2-ε}) */
int pk_vc_no_subquadratic_kernel(int k);

#endif