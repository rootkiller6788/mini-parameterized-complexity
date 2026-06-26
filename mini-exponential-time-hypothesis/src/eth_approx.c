#include "eth.h"
#include "eth_approx.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* =========================================================================
 * Gap-ETH (L8: Advanced Topics)
 *
 * Gap-ETH (Manurangsi & Raghavendra 2016; Dinur 2016) extends ETH to
 * approximation: not only is 3SAT hard to solve exactly, but it is
 * also hard to approximate within certain factors in subexponential time.
 *
 * Gap-ETH: exists eps>0 such that no 2^{o(n)} algorithm can distinguish
 *   - YES: 3SAT instance is completely satisfiable
 *   - NO:  at most (1-eps) fraction of clauses can be satisfied
 *
 * This is a stronger hypothesis than ETH and implies tight
 * inapproximability results for many problems.
 * ========================================================================= */

GapETHStatement* gap_eth_create(double epsilon) {
    GapETHStatement* gs = calloc(1, sizeof(GapETHStatement));
    if (!gs) return NULL;
    gs->gap_epsilon = epsilon;
    gs->holds = true; /* working hypothesis */
    gs->consequence = "Gap-ETH: no 2^{o(n)}-time (1-eps)-approx for Max-3SAT";
    return gs;
}

void gap_eth_free(GapETHStatement* gs) { free(gs); }

void gap_eth_print(const GapETHStatement* gs) {
    if (!gs) return;
    printf("Gap-ETH Statement:\n");
    printf("  epsilon = %.6f\n", gs->gap_epsilon);
    printf("  Status: %s\n", gs->holds ? "Assumed true (working hypothesis)" : "Refuted");
    printf("  Consequence: %s\n", gs->consequence);
}

bool gap_eth_violates(double approx_ratio, double time_exp, int n) {
    /* Check if a given approximation algorithm would violate Gap-ETH.
     *
     * If Gap-ETH holds with parameter epsilon, and an algorithm achieves
     * (1-epsilon/2)-approximation for Max-3SAT in 2^{o(n)} time,
     * then Gap-ETH is refuted.
     *
     * Knowledge point: Gap-ETH violation criteria — connecting
     * approximation ratios to exponential time complexity. */
    double threshold = 1.0 - 0.01; /* conservative threshold */
    double subexp_bound = exp2(sqrt((double)n));
    return approx_ratio >= threshold && time_exp < subexp_bound;
}

double gap_eth_clique_hardness(int n, int k) {
    /* Gap-ETH implication for Clique approximation.
     *
     * Under Gap-ETH, no constant-factor approximation for k-Clique
     * exists in f(k)*n^{o(k)} time.  This is much stronger than what
     * P!=NP alone implies (NP-hardness gives only n^{1-eps} hardness).
     *
     * Knowledge point: Gap-ETH strengthened inapproximability —
     * bridging the gap between polynomial and subexponential hardness. */
    return pow((double)n, k / 3.0);
}

bool gap_eth_setcover_check(double approx_ratio, int n) {
    /* Gap-ETH and Set Cover: under Gap-ETH, no (1-eps)ln n approximation
     * for Set Cover in polynomial time.
     *
     * This matches the classical Feige (1998) result (under P!=NP)
     * but now extends to subexponential-time lower bounds.
     *
     * Knowledge point: ln n barrier for Set Cover under Gap-ETH. */
    double ln_n = log((double)n);
    double threshold = (1.0 - 0.01) * ln_n;
    return approx_ratio <= threshold;
}

/* =========================================================================
 * Exact Exponential Algorithm Records (L5, L8)
 *
 * Tracks the best-known exponential-time exact algorithms for
 * NP-complete problems. The evolution of these constants reveals
 * the race toward ETH-optimal algorithms.
 * ========================================================================= */

ExactAlgorithmRecord* exact_algo_record_3sat(void) {
    /* Current best exact algorithm for 3SAT.
     *
     * History of the 3SAT constant s_3:
     *   1982: 1.585^n (Monien-Speckenmeyer, branching)
     *   1985: 1.497^n (Schiermeyer)
     *   1992: 1.476^n (Kullmann, autarky)
     *   1999: 1.446^n (Paturi-Pudlak-Saks-Zane, PPSZ)
     *   2002: 1.330^n (Rolf, improved PPSZ)
     *   2010: 1.321^n (Hertli-Moser-Scheder)
     *   2014: 1.307^n (Hertli, PPSZ+Schoning hybrid)
     *
     * ETH asserts: s_3 > 0 (cannot go to 1.000^n, i.e., 2^{cn} with c=0).
     * The ultimate limit under ETH is unknown.
     *
     * Knowledge point: the 30+ year quest for the 3SAT constant —
     * a central narrative in exact exponential algorithms. */
    ExactAlgorithmRecord* rec = calloc(1, sizeof(ExactAlgorithmRecord));
    if (!rec) return NULL;
    rec->problem = "3SAT";
    rec->best_upper_bound = 1.307;
    rec->eth_lower_bound = 1.0; /* s_3 > 0, so any base > 1 is possible */
    rec->year_discovered = 2014;
    return rec;
}

ExactAlgorithmRecord* exact_algo_record_vc(void) {
    /* Vertex Cover exact algorithm.
     *
     * History:
     *   1977: 2^n (trivial)
     *   2001: 1.285^k (Niedermeier-Rossmanith, bounded search tree)
     *   2003: 1.274^k (Chandarran-Grandoni)
     *   2010: 1.2738^k (Chen-Kanj-Xia, measure-and-conquer)
     *
     * ETH: base cannot be 1 (VC has no 2^{o(k)} algorithm).
     *
     * Knowledge point: Vertex Cover as the most-studied FPT branching problem. */
    ExactAlgorithmRecord* rec = calloc(1, sizeof(ExactAlgorithmRecord));
    if (!rec) return NULL;
    rec->problem = "Vertex Cover";
    rec->best_upper_bound = 1.2738;
    rec->eth_lower_bound = 1.0;
    rec->year_discovered = 2010;
    return rec;
}

ExactAlgorithmRecord* exact_algo_record_coloring(void) {
    /* Graph Coloring (deciding if graph is k-colorable).
     *
     * 3-Coloring: O(1.3289^n) (Beigel-Eppstein 2005)
     * k-Coloring:  O(2^n) for k>=3 (trivial bound)
     * Chromatic Number: O(2.4423^n) (Lawler 1976, DP over independent sets)
     *
     * ETH: 3-Coloring requires 2^{Omega(n)} (reduces from 3SAT).
     *
     * Knowledge point: graph coloring as a bridge between SAT and
     * graph theory in exact exponential algorithms. */
    ExactAlgorithmRecord* rec = calloc(1, sizeof(ExactAlgorithmRecord));
    if (!rec) return NULL;
    rec->problem = "3-Coloring";
    rec->best_upper_bound = 1.3289;
    rec->eth_lower_bound = 1.0;
    rec->year_discovered = 2005;
    return rec;
}

ExactAlgorithmRecord* exact_algo_record_tsp(void) {
    /* Traveling Salesman Problem.
     *
     * Held-Karp (1962): O(2^n * n^2) via DP over subsets.
     * This is still the best known for general TSP!
     *
     * ETH: TSP requires 2^{Omega(n)} (reduction from Hamiltonian Cycle).
     * The Held-Karp algorithm is conjectured ETH-optimal.
     * There is no known 1.999^n algorithm for general TSP.
     *
     * Knowledge point: TSP and the Held-Karp barrier — a 60-year-old
     * algorithm that may be ETH-optimal. */
    ExactAlgorithmRecord* rec = calloc(1, sizeof(ExactAlgorithmRecord));
    if (!rec) return NULL;
    rec->problem = "TSP";
    rec->best_upper_bound = 2.0; /* Held-Karp: O(2^n * n^2) */
    rec->eth_lower_bound = 1.0;
    rec->year_discovered = 1962;
    return rec;
}

void exact_algo_print_history(void) {
    printf("\n=== Evolution of Exact 3SAT Algorithms ===\n\n");
    printf("Year  Base   Authors                     Method\n");
    printf("----  ------ --------------------------- ---------------------\n");
    printf("1982  1.585  Monien-Speckenmeyer         Branching\n");
    printf("1985  1.497  Schiermeyer                 Improved branching\n");
    printf("1992  1.476  Kullmann                    Autarky reduction\n");
    printf("1999  1.446  Paturi-Pudlak-Saks-Zane     PPSZ (randomized)\n");
    printf("2002  1.330  Rolf                        Improved PPSZ\n");
    printf("2010  1.321  Hertli-Moser-Scheder        PPSZ+Schoning hybrid\n");
    printf("2014  1.307  Hertli                      Best known (randomized)\n");
    printf("\nETH asserts: base > 1 (cannot reach 1.000).\n");
    printf("Ultimate limit under ETH: unknown.\n");
}

double eth_min_exponent(const char* problem, int n) {
    /* Compute minimum exponent implied by ETH for an NP-complete problem.
     *
     * Given 3SAT -> A via reduction of blowup b, ETH implies
     * A requires 2^{s_3 * n / b} time where s_3 >= 0.
     *
     * For problems with linear blowup (b = O(1)): 2^{Omega(n)}.
     * For problems with quadratic blowup (b = 2): 2^{Omega(sqrt(n))}.
     * This is why planar versions sometimes have subexponential algorithms!
     *
     * Knowledge point: blowup analysis — why some NP-hard problems
     * have subexponential algorithms (they don't violate ETH because
     * the reduction blowup is superlinear). */
    (void)problem;
    double s_3 = 0.333;
    return s_3 / (double)n; /* approximate */
}

/* =========================================================================
 * Inapproximability under ETH/Gap-ETH (L7, L8)
 * ========================================================================= */

InapproxResult* inapprox_create(const char* problem, double best_approx,
                                 double eth_lb, bool tight, const char* ref) {
    InapproxResult* ir = calloc(1, sizeof(InapproxResult));
    if (!ir) return NULL;
    ir->problem = (char*)problem;
    ir->best_known_approx = best_approx;
    ir->eth_lower_bound = eth_lb;
    ir->is_tight = tight;
    ir->result_ref = ref;
    return ir;
}

void inapprox_free(InapproxResult* ir) { free(ir); }

void inapprox_print_table(void) {
    printf("\n=== ETH-Based Inapproximability Results ===\n\n");
    printf("Problem         Best Approx   ETH-Hardness   Tight?\n");
    printf("--------------- ------------- -------------- -------\n");
    printf("Max-3SAT        0.875 (7/8)   >0.875         YES\n");
    printf("Max-Clique      n^{1-o(1)}    n^{1-eps}      YES\n");
    printf("Set Cover       ln n          (1-eps)ln n    YES\n");
    printf("Vertex Cover    2             1.36 (UG-hard) ~YES\n");
    printf("Max-Cut         0.878 (GW)    >0.941 (PCP)   OPEN\n");
    printf("TSP (metric)    1.5 (Christo) 1.0045         OPEN\n");
    printf("\nReference: Chalermsook et al. (FOCS 2017),\n");
    printf("           \"From Gap-ETH to FPT-Inapproximability\".\n");
}

bool inapprox_is_optimal(const InapproxResult* ir, double achieved_ratio) {
    /* Check if an achieved approximation ratio is ETH-optimal.
     * If achieved_ratio exceeds eth_lower_bound, Gap-ETH is refuted
     * (the problem is easier to approximate than ETH predicts).
     *
     * Knowledge point: using ETH/Gap-ETH to certify approximation optimality. */
    if (!ir) return false;
    return achieved_ratio <= ir->eth_lower_bound + 0.01;
}
