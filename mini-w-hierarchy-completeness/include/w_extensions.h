#ifndef W_EXTENSIONS_H
#define W_EXTENSIONS_H
#include "w_hierarchy.h"

/*
 * w_extensions.h -- Extended W-Hierarchy Type Definitions (L8, L9)
 *
 * This header defines advanced data structures and functions for:
 * L8: Courcelle's Theorem applications, MSO model checking
 * L9: ETH-based lower bounds, parameterized approximation
 */

/* ================================================================
 * L8: Courcelle's Theorem Application Structures
 * ================================================================ */

/* DP state for Courcelle's algorithm on tree decomposition.
 * Each bag B_t maintains a set of equivalence classes of
 * assignments to free variables restricted to B_t.
 * State size: O(2^{w * q}) for treewidth w and q free vars. */
typedef struct {
    int* assignment;       /* Assignment to free vars in this bag */
    int  num_assignments;  /* Number of assignments in equivalence class */
    bool is_accepting;     /* Whether class leads to acceptance */
    int  class_id;         /* Equivalence class identifier */
} CourcelleState;

/* Bottom-up DP table for one bag in tree decomposition */
typedef struct {
    CourcelleState* states;  /* Array of equivalence classes */
    int             num_states;
    int             bag_index;
    int             bag_size;
    int*            bag_vertices; /* Vertices in this bag */
} CourcelleBagDP;

/* ================================================================
 * L9: Parameterized Approximation
 * ================================================================ */

/* Approximation scheme for parameterized problems.
 * An fpt-approximation algorithm for (P,k) with ratio rho
 * runs in f(k)*poly(n) time and achieves approximation ratio rho.
 */
typedef enum {
    APX_FPT_CONSTANT,   /* Constant-factor FPT approximation */
    APX_FPT_LOG,        /* O(log n) FPT approximation */
    APX_FPT_SUBLINEAR,  /* o(n) FPT approximation */
    APX_W1_HARD,        /* No FPT approximation unless FPT=W[1] */
    APX_NO_POLY         /* No poly-time approximation unless P=NP */
} ApproximationClass;

typedef struct {
    char*              problem_name;
    ApproximationClass apx_class;
    double             best_ratio;
    double             (*apx_algorithm)(void* instance, int k);
    char*              hardness_ref;
} ApxResult;

/* ================================================================
 * L9: ETH/SETH Analysis
 * ================================================================ */

/* ETH-based runtime lower bound for a parameterized problem */
typedef struct {
    char*  problem_name;
    int    parameter;
    double exponent_base;    /* n^{Omega(k^c)} bound */
    double constant_factor;  /* f(k) = 2^{Omega(k^c)} */
    bool   conditional_on_eth;
    bool   conditional_on_seth;
    char*  reference;
} ETHLowerBound;

/* ================================================================
 * Extended Function Declarations
 * ================================================================ */

/* Advanced graph property functions */
int  max_clique_bruteforce(int n, bool** adj);
int  chromatic_lower_bound(int n, bool** adj);
int  greedy_dominating_set(int n, bool** adj, int* out_set);
int  estimate_weft_from_structure(const char* desc);

/* W-hierarchy advanced analysis */
const char* w_classification_explanation(WClass c);
bool verify_fpt_properties(const char* algo, double (*f)(double), double exp);
bool is_problem_harder_than(const char* a, const char* b);

/* ETH lower bound computation */
double eth_runtime_lower_bound(const char* problem, int n, int k);
bool   eth_implies_no_polynomial_kernel(const char* problem);
double seth_runtime_lower_bound(const char* problem, int n, int k);

/* Parameterized approximation */
ApxResult* apx_analyze(const char* problem_name);
void       apx_free(ApxResult* ar);
double     apx_greedy_setcover(int universe_sz, int num_sets, int** sets, int* sizes);
double     apx_greedy_vertexcover(int n, bool** adj, int* cover_out);

/* Courcelle DP helpers */
CourcelleState*   courcelle_state_create(int num_vars);
void              courcelle_state_free(CourcelleState* cs);
CourcelleBagDP*   courcelle_bag_create(int bag_idx, int bag_sz, const int* verts);
void              courcelle_bag_free(CourcelleBagDP* bag);
bool              courcelle_dp_join(CourcelleBagDP* b1, CourcelleBagDP* b2,
                                    CourcelleBagDP* result);

/* Problem instance conversion utilities */
KCliqueInstance*      kvc_to_kclique(const KVertexCoverInstance* vc);
KDominatingSetInstance* kvc_to_kds(const KVertexCoverInstance* vc);
KSetCoverInstance*    kds_to_ksc_extended(const KDominatingSetInstance* ds);

#endif /* W_EXTENSIONS_H */
