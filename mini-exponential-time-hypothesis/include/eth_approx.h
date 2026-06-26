#ifndef ETH_APPROX_H
#define ETH_APPROX_H

/*
 * eth_approx.h — ETH-Based Inapproximability and Exact Algorithms
 *
 * Connects the Exponential Time Hypothesis to hardness of approximation
 * and the design of optimal exponential-time algorithms.
 *
 * Reference: Moshkovitz, "The Projection Games Conjecture and the NP-Hardness
 *            of ln n-Approximating Set-Cover", Theory of Computing, 2015.
 *            Chalermsook et al., "From Gap-ETH to FPT-Inapproximability",
 *            FOCS 2017.
 *
 * Knowledge Coverage:
 *   L1 - Gap-ETH, inapproximability definitions
 *   L7 - Applications to practical approximation limits
 *   L8 - Exact exponential algorithms parameterized by measure
 *   L9 - Research frontiers: Gap-ETH vs PCP theorem
 */

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

/* ---------------------------------------------------------------------------
 * L1: Gap-ETH and approximation hardness
 * ------------------------------------------------------------------------- */

/**
 * Gap-ETH (Manurangsi-Raghavendra 2016, Dinur 2016):
 *
 * There exists ε>0 such that no 2^{o(n)}-time algorithm can distinguish
 * between a 3SAT instance that is completely satisfiable and one where
 * at most (1-ε) fraction of clauses can be simultaneously satisfied.
 *
 * Gap-ETH ⇒ tight hardness of approximation for many problems (e.g.,
 * no constant-factor approximation for Clique in subexponential time).
 */
typedef struct {
    double gap_epsilon;          /* the gap parameter ε */
    bool   holds;               /* assume true (working hypothesis) */
    const char* consequence;    /* what Gap-ETH implies */
} GapETHStatement;

/**
 * Approximation-preserving reduction types.
 *
 *  AP_LINEAR:  α-approximation for B ⇒ c·α-approximation for A
 *  AP_GAP:     gap-preserving, hardness of approximation transfers
 *  AP_PTIME:   polynomial-time, standard AP-reduction
 */
typedef enum {
    AP_LINEAR,
    AP_GAP,
    AP_PTIME
} APReductionType;

/**
 * An inapproximability result under ETH/Gap-ETH.
 */
typedef struct {
    char*     problem;
    double    best_known_approx;     /* best known polynomial-time approx factor */
    double    eth_lower_bound;       /* ETH-implied hardness threshold */
    bool      is_tight;              /* whether best ≈ threshold (optimal) */
    const char* result_ref;
} InapproxResult;

/* =========================================================================
 * Exact exponential algorithms
 * ========================================================================= */

/**
 * Measure-and-conquer analysis: many NP-hard problems admit
 * exact algorithms faster than 2^n.  Measure = n - k where
 * k captures structural properties.
 *
 * Example: 3SAT in O(1.307^n) (Hertli 2014), beating naive 2^n.
 * ETH asserts the exponent must stay bounded away from 0.
 */
typedef struct {
    char*   problem;
    double  best_upper_bound;   /* best known exact algorithm exponent */
    double  eth_lower_bound;    /* what ETH predicts as minimum */
    int     year_discovered;    /* year of best upper bound */
} ExactAlgorithmRecord;

/**
 * Key insight: ETH implies lower bounds on the constant in the exponent.
 * For 3SAT, let s_3 = inf{c : 3SAT can be solved in O(2^{c·n})}.
 * ETH asserts s_3 > 0.  Currently known: 0 < s_3 ≤ 0.386.
 * (The upper bound from randomized algorithms, PPSZ+Schöning hybrid.)
 */

/* =========================================================================
 * Gap-ETH and Approximation API
 * ========================================================================= */

/** Create a Gap-ETH statement. */
GapETHStatement* gap_eth_create(double epsilon);

/** Release Gap-ETH statement. */
void gap_eth_free(GapETHStatement* gs);

/** Print Gap-ETH statement with consequences. */
void gap_eth_print(const GapETHStatement* gs);

/**
 * Check whether a given approximation algorithm would violate Gap-ETH.
 * If Gap-ETH holds with parameter ε, and the algorithm achieves
 * (1-ε/2)-approximation for Max-3SAT in 2^{o(n)} time, Gap-ETH is refuted.
 */
bool gap_eth_violates(double approx_ratio, double time_exp, int n);

/**
 * Gap-ETH implication for Clique: no constant-factor approximation
 * in f(k)·n^{o(k)} time for k-Clique.
 */
double gap_eth_clique_hardness(int n, int k);

/**
 * Gap-ETH implication for Set Cover: no (1-ε)ln n approximation
 * in polynomial time (matching Feige's 1998 result via PCP,
 * but now with subexponential-time lower bounds via Gap-ETH).
 */
bool gap_eth_setcover_check(double approx_ratio, int n);

/* --- Exact Algorithm Records --- */

/** Retrieve the current best known upper bounds for exact algorithms. */
ExactAlgorithmRecord* exact_algo_record_3sat(void);
ExactAlgorithmRecord* exact_algo_record_vc(void);
ExactAlgorithmRecord* exact_algo_record_coloring(void);
ExactAlgorithmRecord* exact_algo_record_tsp(void);

/** Print a table of the evolution of exact 3SAT algorithm exponents. */
void exact_algo_print_history(void);

/**
 * Compute the minimum exponent implied by ETH for a given NP-complete
 * problem, based on linear-size reductions from 3SAT.
 *
 * If 3SAT → A via reduction of size blowup b, then
 * ETH ⇒ A requires 2^{s_3 · n / b}.
 */
double eth_min_exponent(const char* problem, int n);

/* --- Inapproximability Results --- */

/** Create an inapproximability record. */
InapproxResult* inapprox_create(const char* problem, double best_approx,
                                 double eth_lb, bool tight, const char* ref);

void inapprox_free(InapproxResult* ir);

/** Print all known ETH-based inapproximability results. */
void inapprox_print_table(void);

/**
 * Check if a new approximation result would be optimal under ETH.
 * If achieved_ratio ≤ eth_lower_bound, Gap-ETH is refuted.
 */
bool inapprox_is_optimal(const InapproxResult* ir, double achieved_ratio);

#endif /* ETH_APPROX_H */
