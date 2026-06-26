#ifndef ETH_REDUCTIONS_H
#define ETH_REDUCTIONS_H

/*
 * eth_reductions.h — ETH/SETH-Based Reductions and Fine-Grained Complexity
 *
 * Implements the framework for transferring lower bounds between problems
 * using subexponential/linear-time reductions.
 *
 * Reference: Williams, "On the Complexity of Computational Problems",
 *            ACM Transactions on Computation Theory, 2015.
 *            Cygan et al., "Parameterized Algorithms" (2015).
 *
 * Knowledge Coverage:
 *   L2 - Fine-grained reductions, subexponential reduction families
 *   L5 - SETH-hardness reductions (CNF-SAT → OV, OV → pattern matching)
 *   L7 - Applications to database queries and string algorithms
 *   L8 - Reductions as lower-bound transfer mechanisms
 */

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * L2: Reduction types
 * ------------------------------------------------------------------------- */

/**
 * Fine-grained reduction: A reduces to B in time T(n) with blow-up b(n).
 * If A requires T_A(n) time and A ≤_T B, then B requires T_A(n)/b(n) time.
 *
 * Key property: the reduction must be sub-polynomial in the exponent.
 */
typedef struct {
    char*  from_problem;    /* source problem */
    char*  to_problem;      /* target problem */
    double time_factor;     /* T_reduce(n) = n^{time_factor} */
    double blowup_factor;   /* instance size blowup: n → n^{blowup_factor} */
    bool   is_seth_tight;   /* whether the bound is SETH-tight */
    const char* reference;  /* literature reference */
} FineGrainReduction;

/**
 * A chain of reductions: A → A_1 → A_2 → ... → B.
 * Used to transfer lower bounds transitively.
 */
typedef struct {
    FineGrainReduction* reductions;
    int                 length;
    int                 capacity;
} ReductionChain;

/* ---------------------------------------------------------------------------
 * L5: Canonical SETH-reduction problems
 * ------------------------------------------------------------------------- */

/** Orthogonal Vectors (OV) problem instance.
 *
 *  Input: Two sets A,B of n vectors in {0,1}^d.
 *  Output: Are there a∈A, b∈B such that a·b = 0 (over integers)?
 *
 *  SETH-hard: OV requires n^{2-o(1)} time under SETH (Williams 2005).
 */
typedef struct {
    int     n;              /* number of vectors per set */
    int     d;              /* dimension */
    int**   set_A;          /* n × d binary matrix */
    int**   set_B;          /* n × d binary matrix */
} OVInstance;

/** Hitting Set instance.
 *
 *  Input: Universe U of size n, family S of m subsets, integer k.
 *  Output: Exists H ⊆ U with |H| ≤ k such that ∀S∈S: H ∩ S ≠ ∅?
 *
 *  SETH-hard: Hitting Set with sets of size c·log n requires
 *  (2-ε)^n time under SETH (Cygan et al. 2016).
 */
typedef struct {
    int     n_universe;     /* |U| */
    int     n_sets;         /* |S| */
    int     k;              /* hitting set size */
    int**   sets;           /* S[i] = array of set elements, -1 terminated */
    int*    set_sizes;
} HittingSetInstance;

/* =========================================================================
 * Reduction API
 * ========================================================================= */

/**
 * Create a fine-grained reduction descriptor.
 */
FineGrainReduction* fgr_create(const char* from, const char* to,
                                double time_factor, double blowup_factor,
                                bool seth_tight, const char* ref);

void fgr_free(FineGrainReduction* r);
void fgr_print(const FineGrainReduction* r);

/**
 * Build a reduction chain from a source problem to a target through
 * a sequence of intermediate reductions.
 */
ReductionChain* rc_create(void);
void rc_add_reduction(ReductionChain* rc, FineGrainReduction* r);
void rc_free(ReductionChain* rc);
void rc_print(const ReductionChain* rc);

/**
 * Compute the SETH-derived time lower bound transferred through a
 * reduction chain.  If SETH holds and chain is valid, the target problem
 * requires at least the returned lower bound.
 */
double rc_seth_lower_bound(const ReductionChain* rc, int n);

/* --- OV Problem --- */

OVInstance* ov_create(int n, int d);
void ov_free(OVInstance* ov);
void ov_random(OVInstance* ov);   /* fill with random {0,1} vectors */

/**
 * Brute-force OV solver: O(n^2 · d).  SETH asserts this is optimal
 * (up to n^{o(1)} factors in the exponent).
 */
bool ov_solve_bruteforce(const OVInstance* ov);

/**
 * Check if an algorithm with complexity T(n,d) would refute SETH
 * when applied to OV.  Returns true if T is "too efficient" under SETH.
 */
bool ov_seth_violates(double T_n, double T_d, int n, int d);

/* --- Hitting Set Problem --- */

HittingSetInstance* hs_create(int n_universe, int n_sets, int k);
void hs_free(HittingSetInstance* hs);

/**
 * The classic ETH implication: Hitting Set parameterized by k has
 * no 2^{o(k)}·n^{O(1)} algorithm unless ETH fails.
 */
bool hs_eth_lower_bound_check(const HittingSetInstance* hs);

/* --- Standard Reductions --- */

/**
 * 3SAT → CLIQUE: standard NP-completeness reduction.
 * Given a 3CNF formula F with m clauses, constructs a graph G with
 * 3m vertices where F has a clique of size m iff F is satisfiable.
 * Returns the constructed graph (caller frees).
 */
void* reduce_3sat_to_clique(const void* cnf_3sat, int* out_n, int* out_k);

/**
 * CLIQUE → VERTEX COVER: complement graph reduction.
 * G has a k-clique iff complement(G) has an (n-k)-vertex cover.
 */
void* reduce_clique_to_vc(const void* graph, int k, int* out_k);

/**
 * 3SAT → SUBSET SUM: via binary encoding of clauses.
 * Demonstrates ETH-lower bounds for weakly-NP-hard problems.
 */
void* reduce_3sat_to_subset_sum(const void* cnf_3sat, int* out_n, int* out_target);

/**
 * CNF-SAT → OV (SETH-hardness): standard reduction from k-CNF-SAT
 * to Orthogonal Vectors that establishes OV's SETH-hardness.
 * This is the foundational SETH reduction (Williams 2005).
 *
 * Time: O*(2^{n/2}) → OV-instance of size N = O(2^{n/2}), d = O(m).
 */
OVInstance* reduce_cnfsat_to_ov(const void* cnf, int n);

/**
 * SETH-tightness checker: given a proposed OV algorithm running in
 * time O(n^{c}), determine whether c < 2 would refute SETH in
 * combination with known reductions.
 */
bool seth_tightness_ov(double c_exponent);

/**
 * Print a comprehensive table of known SETH-hard problems and
 * their fine-grained lower bounds.
 */
void seth_print_hardness_table(void);

#endif /* ETH_REDUCTIONS_H */
