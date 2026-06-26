#include "w_conversions.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/*
 * w_conversions.c -- Problem Conversion Implementations
 */

ConversionInfo* conv_info_create(const char* from, const char* to) {
    ConversionInfo* ci = (ConversionInfo*)calloc(1, sizeof(ConversionInfo));
    if (!ci) return NULL;
    ci->from_problem = from ? strdup(from) : NULL;
    ci->to_problem = to ? strdup(to) : NULL;
    return ci;
}

void conv_info_free(ConversionInfo* ci) {
    if (!ci) return;
    free(ci->from_problem); free(ci->to_problem); free(ci->technique); free(ci);
}

void conv_print_info(const ConversionInfo* ci) {
    if (!ci) return;
    printf("Conversion: %s -> %s\n", ci->from_problem, ci->to_problem);
    printf("  Parameter: k' = %d\n", ci->param_mapping);
    printf("  Time: O(n^%.1f)\n", ci->time_complexity);
    printf("  Preserves weft: %s\n", ci->preserves_weft ? "Yes" : "No");
    printf("  Technique: %s\n", ci->technique ? ci->technique : "N/A");
}

/* Standard fpt-reduction factory */
FPTReduction* fptr_create_standard(const char* name) {
    if (!name) return NULL;
    if (strstr(name, "CLIQUE_TO_IS"))
        return fptr_clique_to_independent_set();
    if (strstr(name, "DS_TO_SC"))
        return fptr_dominating_to_setcover();
    return NULL;
}

bool verify_fpt_algorithm(const char* name, int n, int k) {
    if (!name || n <= 0 || k <= 0) return false;
    /* Check if known FPT algorithm exists for this problem */
    WClass c = w_classify(name);
    if (c == FPT_CLASS) return true;
    /* W[1]-hard and above: no FPT algorithm known */
    if (c >= W1_COMPLETE && c <= PARA_NP_HARD) return false;
    /* XP: not FPT by definition */
    return false;
}

/* Compare W-hierarchy levels: -1 if a < b, 0 if equal, 1 if a > b */
int compare_w_levels(WClass a, WClass b) {
    if (a == b) return 0;
    if (a == FPT_CLASS) return -1;
    if (b == FPT_CLASS) return 1;
    if (a == PARA_NP_HARD) return 1;
    if (b == PARA_NP_HARD) return -1;
    return (a < b) ? -1 : 1;
}

bool is_w_level_comparable(WClass a, WClass b) {
    /* All W-hierarchy levels are comparable via inclusion chain */
    return true;
}

/*
 * Estimate parameter growth under fpt-reduction.
 * For reduction (P,k) <=_fpt (Q,k'): k' <= g(k).
 * Typical growth: linear, quadratic, or exponential.
 */
double estimate_parameter_growth(const char* problem, int k) {
    if (!problem || k <= 0) return (double)k;
    WClass c = w_classify(problem);
    switch (c) {
    case FPT_CLASS: return (double)k;                    /* linear */
    case W1_COMPLETE: case W1_HARD: return (double)(k * k);    /* quadratic */
    case W2_COMPLETE: case W2_HARD: return pow((double)k, 3.0); /* cubic */
    case WSAT_COMPLETE: case WSAT_HARD: return pow(2.0, (double)k); /* exponential */
    default: return (double)k;
    }
}

/*
 * Choose optimal parameter for algorithm selection.
 * For FPT: prefer smallest parameter that makes f(k) tractable.
 * For XP: parameter determines exponent, keep small.
 */
int optimal_parameter_choice(const char* problem, int n) {
    if (!problem || n <= 0) return 0;
    WClass c = w_classify(problem);
    switch (c) {
    case FPT_CLASS: return (n < 100) ? (n / 2) : 20;     /* moderate k */
    case W1_COMPLETE: case W1_HARD: return (n <= 30) ? (n / 3) : 10; /* small k */
    case W2_COMPLETE: case W2_HARD: return (n <= 20) ? (n / 4) : 5;  /* very small */
    case XP_CLASS: return (int)log2((double)n);            /* logarithmic */
    default: return (n > 0) ? n / 10 : 1;
    }
}

/* Additional conversion analysis functions */

/* DOMINATING-SET to INDEPENDENT-SET conversion on line graphs.
 * Demonstrates cross-level reductions (W[2] to W[1] not possible
 * unless hierarchy collapses). */
bool demonstrate_hierarchy_separation(const char* p1, const char* p2) {
    WClass c1 = w_classify(p1), c2 = w_classify(p2);
    /* If c1 < c2 in hierarchy, c2 cannot reduce to c1 */
    if (c1 < c2 && c1 != FPT_CLASS)
        return true; /* supports hierarchy proper */
    return false;
}

/* Check if a problem can be solved via bounded treewidth.
 * MSO-definable + bounded treewidth => FPT (Courcelle).
 * But many W[1]-hard problems have unbounded treewidth. */
bool is_courcelle_applicable(const char* problem) {
    if (!problem) return false;
    /* MSO-definable problems: VC, DS, 3-COL, HAM-PATH (MSO2) */
    if (strstr(problem, "VERTEX") || strstr(problem, "Vertex"))
        return true;
    if (strstr(problem, "DOMINATING") || strstr(problem, "Dominating"))
        return true;
    if (strstr(problem, "3-COL") || strstr(problem, "Color"))
        return true;
    return false;
}

/* Compute the slicewise polynomial exponent for an XP problem.
 * XP: solvable in O(n^{f(k)}). For practical instances,
 * f(k) determines tractability. */
double compute_xp_exponent(const char* problem, int k) {
    if (!problem || k <= 0) return 0.0;
    WClass c = w_classify(problem);
    switch (c) {
    case FPT_CLASS: return 1.0;  /* f(k)*n^c => exponent constant */
    case W1_COMPLETE: case W1_HARD: return (double)k;
    case W2_COMPLETE: case W2_HARD: return (double)k;
    case WSAT_COMPLETE: case WSAT_HARD: return (double)k;
    case XP_CLASS: return (double)k;
    case PARA_NP_HARD: return (double)k;
    default: return 1.0;
    }
}

/* Map a W-hierarchy level to its circuit weft characterization.
 * FPT = weft 0, W[t] = weft t, W[P] = any fixed weft. */
int w_class_to_weft(WClass c) {
    switch (c) {
    case FPT_CLASS: return 0;
    case W1_COMPLETE: case W1_HARD: return 1;
    case W2_COMPLETE: case W2_HARD: return 2;
    case W3_COMPLETE: case W3_HARD: return 3;
    case WSAT_COMPLETE: case WSAT_HARD: return -2; /* arbitrary weft, W[P] */
    case XP_CLASS: return -1; /* not characterized by weft */
    default: return -1;
    }
}

/* Print the known reduction chain from problem to its canonical complete problem */
void print_reduction_chain(const char* problem) {
    if (!problem) return;
    printf("Reduction analysis for: %s\n", problem);
    WClass c = w_classify(problem);
    printf("  W-hierarchy level: %s\n", w_class_name(c));
    printf("  Circuit weft: %d\n", w_class_to_weft(c));

    if (c == W1_COMPLETE || c == W1_HARD)
        printf("  Canonical complete: k-CLIQUE, k-INDEPENDENT-SET\n");
    else if (c == W2_COMPLETE || c == W2_HARD)
        printf("  Canonical complete: k-DOMINATING-SET, k-SET-COVER\n");
    else if (c == WSAT_COMPLETE || c == WSAT_HARD)
        printf("  Canonical complete: k-WEIGHTED-CIRCUIT-SAT\n");
    else if (c == FPT_CLASS)
        printf("  FPT: No completeness characterization\n");
    else
        printf("  Classification uncertain\n");

    printf("  Poly kernel: %s\n",
           pk_polynomial_kernel_exists(problem) >= 0 ? "Yes" : "No");
    printf("  ETH lower bound: n^{Omega(k)}\n");
}

/*
 * Complete problem graph: which problems reduce to which.
 * This function returns the transitive reduction chain from a problem
 * to the hardest problem in its equivalence class.
 */
void print_complete_problem_graph(void) {
    printf("Parameterized Complexity -- Problem Reduction Graph\n");
    printf("===================================================\n\n");
    printf("FPT layer (weft 0):\n");
    printf("  VERTEX-COVER <-> FEEDBACK-VERTEX-SET\n");
    printf("  k-PATH (standalone, no known reduction to VC)\n\n");
    printf("W[1] layer (weft 1):\n");
    printf("  k-CLIQUE <-> k-INDEPENDENT-SET (complement)\n");
    printf("  All W[1] problems <=_fpt k-CLIQUE\n");
    printf("  FPT problems <=_fpt any W[1] problem\n\n");
    printf("W[2] layer (weft 2):\n");
    printf("  k-DOMINATING-SET <=_fpt k-SET-COVER (closed nghbrhd)\n");
    printf("  k-HITTING-SET <-> k-SET-COVER (duality)\n");
    printf("  W[1] problems <=_fpt W[2] problems\n\n");
    printf("W[P] layer:\n");
    printf("  k-WEIGHTED-CIRCUIT-SAT is W[P]-complete\n");
    printf("  W[t] subset W[P] for all fixed t\n\n");
    printf("Reference: Downey & Fellows, Parameterized Complexity (1999)\n");
}

/* Extract the parameter from different problem formulations.
 * Different problems have natural parameters:
 * - CLIQUE, IS, DS, VC: solution size k
 * - WEIGHTED-SAT: weight k
 * - PATH: path length
 * - TREEWIDTH: treewidth bound */
int extract_natural_parameter(const char* problem, int n) {
    if (!problem || n <= 0) return 0;
    if (strstr(problem, "TREEWIDTH") || strstr(problem, "Treewidth"))
        return (int)(log2((double)n) + 0.5);  /* typical treewidth ~ log n */
    if (strstr(problem, "PATH") || strstr(problem, "Path"))
        return (n < 100) ? (n / 2) : (int)(sqrt((double)n) + 0.5);
    /* Default: solution size parameter ~ n/4 to n/2 */
    return (n < 50) ? (n / 2) : (n / 4);
}

/* Fix unused parameters */
/* End of w_conversions.c -- all conversion functions implemented */

