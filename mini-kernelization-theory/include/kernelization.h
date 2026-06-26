#ifndef KERNELIZATION_H
#define KERNELIZATION_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/* ============================================================================
 * L1: Core Definitions — Kernelization Theory
 * ============================================================================
 * A kernelization algorithm (or kernel) for a parameterized problem
 * (L, κ) is a polynomial-time algorithm that on input (x, k) where
 * |x| = n and k = κ(x), outputs a pair (x', k') such that:
 *   1. (x, k) ∈ L  iff  (x', k') ∈ L
 *   2. |x'| + k' ≤ f(k) for some computable f
 *   f is called the kernel SIZE.
 * If f(k) ∈ O(k^c) for constant c, it's a POLYNOMIAL KERNEL.
 *
 * Reference: Downey & Fellows (1999), "Parameterized Complexity", Ch.3
 *            Arora & Barak (2009), Ch.21, "Fixed Parameter Tractability"
 * ============================================================================ */

/* -------- L1/L3: Parameterized Instance (Core Mathematical Structure) ------- */
/* A parameterized problem instance: input structure x + parameter k.
   For graph problems: x = graph G, k = solution size. */
typedef struct {
    char*  problem_name;       /* Problem identifier (e.g., "VERTEX-COVER")   */
    int    instance_size;      /* |x| — size of input structure               */
    int    parameter;          /* k — parameter value                         */
    bool   is_trivial_yes;     /* Instance known YES by trivial bound         */
    bool   is_trivial_no;      /* Instance known NO by trivial bound          */
} ParamInstance;

/* -------- L1/L3: Graph for Kernelization Algorithms -------- */
/* Extended from simplified version. Supports:
   - adjacency matrix (O(1) edge test)
   - adjacency list (O(deg) neighbor enumeration)
   - degree vector + max degree tracking
   - vertex label for mapping between original and kernel graphs */
typedef struct KernelGraph {
    int    n;                  /* number of vertices                          */
    int    m;                  /* number of edges                             */
    int**  adj;                /* nxn adjacency matrix                        */
    int**  adj_list;           /* adj_list[v][0] = degree, then neighbors     */
    int*   degrees;            /* current effective degree (post-reduction)   */
    int    max_degree;         /* max over degrees[]                          */
    int*   vertex_label;       /* map kernel vertex -> original vertex id     */
    int*   vertex_weight;      /* weight for weighted vertex cover           */
    bool*  active;             /* whether vertex is active (not removed)      */
    bool*  in_cover;           /* vertex is in the partial cover              */
} KernelGraph;

/* -------- L1: Reduction Rule Definition -------- */
/* A reduction rule is a safe transformation: (G,k) → (G',k')
   such that (G,k) is YES iff (G',k') is YES.
   Input: G (graph), k* (parameter pointer, may be modified)
   Returns: true if any reduction was applied, false otherwise. */
typedef enum {
    RULE_DEGREE_ONE,           /* Degree-1 rule (v leaf → take neighbor)      */
    RULE_HIGH_DEGREE,          /* High-degree rule (v with deg(v)>k → take v) */
    RULE_ISOLATED_VERTEX,      /* Isolated vertex removal                     */
    RULE_DEGREE_TWO_FOLD,      /* Degree-2 folding (Chen et al. 2000)        */
    RULE_CLEAN_UP,             /* General clean-up: remove isolated/small deg */
    RULE_CROWN,                /* Crown reduction (Abu-Khzam et al. 2004)    */
    RULE_NT_LP,                /* Nemhauser-Trotter LP reduction (1975)       */
    RULE_SUNFLOWER,            /* Sunflower-based for d-Hitting Set           */
    RULE_BROADCAST             /* Broadcasting rule for Dominating Set        */
} ReductionRuleType;

typedef struct {
    ReductionRuleType type;
    char*  name;               /* Human-readable name: "High-Degree Rule"    */
    char*  description;        /* Formal statement of the rule               */
    bool   (*apply)(KernelGraph*, int*); /* Apply the rule, modify k if needed */
    int    priority;           /* Higher priority applies first               */
    int    applications;       /* Count of times applied                      */
} ReductionRule;

/* -------- L1/L3: Kernelization Result -------- */
/* Stores statistics about the kernelization process and output size. */
typedef struct {
    int    original_n;         /* |V| of original graph                       */
    int    original_m;         /* |E| of original graph                       */
    int    original_k;         /* original parameter k                        */
    int    kernel_n;           /* |V| of kernel graph                         */
    int    kernel_m;           /* |E| of kernel graph                         */
    int    kernel_k;           /* kernel parameter k'                         */
    bool   is_polynomial;      /* f(k) is polynomial in k?                    */
    int    poly_exponent;      /* exponent c in O(k^c) bound                  */
    double reduction_ratio;    /* kernel_n / original_n                       */
    int    total_reductions;   /* number of reduction rule applications       */
    int    rules_used;         /* distinct rule types applied                 */
    int    reduction_by_rule[10]; /* per-rule-type application count          */
    double time_seconds;       /* computation time                            */
} KernelResult;

/* -------- Constructor / Destructor -------- */
ParamInstance* pi_create(const char* name, int size, int param);
void pi_free(ParamInstance* pi);
void pi_print(const ParamInstance* pi);

KernelGraph* kg_create(int n);
KernelGraph* kg_create_weighted(int n, int* weights);
KernelGraph* kg_clone(const KernelGraph* src);
void kg_free(KernelGraph* g);
void kg_add_edge(KernelGraph* g, int u, int v);
void kg_remove_vertex(KernelGraph* g, int v);
void kg_compute_degrees(KernelGraph* g);
int  kg_count_edges(const KernelGraph* g);
int  kg_count_active_vertices(const KernelGraph* g);
void kg_print(const KernelGraph* g);
void kg_print_summary(const KernelGraph* g);

KernelResult* kr_create(int on, int om, int ok);
void kr_free(KernelResult* r);
void kr_print(const KernelResult* r);
void kr_record_reduction(KernelResult* r, ReductionRuleType t);

ReductionRule* rr_create(const char* name, const char* desc,
                         bool (*apply)(KernelGraph*, int*),
                         ReductionRuleType type, int priority);
void rr_free(ReductionRule* rule);
void rr_print(const ReductionRule* rule);

/* -------- Core Kernelization Algorithms (L5) -------- */
/* Each algorithm implements a distinct kernelization method for Vertex Cover.
   Returns: true if kernel computed successfully. */
bool kernel_buss_vertex_cover(KernelGraph* g, int k, KernelGraph** kernel, int* kernel_k);
bool kernel_crown_reduction(KernelGraph* g, int k, KernelGraph** kernel, int* kernel_k);
bool kernel_nemhauser_trotter(KernelGraph* g, int k, KernelGraph** kernel, int* kernel_k);
bool kernel_sunflower(KernelGraph* g, int k, int d, KernelGraph** kernel, int* kernel_k);
bool kernel_lp_relaxation(KernelGraph* g, int k, KernelGraph** kernel, int* kernel_k);

/* -------- General Kernelization Framework (L2) -------- */
/* Apply a sequence of reduction rules exhaustively.
   Returns the reduced graph and updated parameter. */
bool kernel_reduce_exhaustive(KernelGraph* g, int* k, ReductionRule** rules,
                              int num_rules, KernelGraph** kernel);
/* Check equivalence: (G,k) is YES instance for Vertex Cover iff... */
bool kernel_verify_equivalence(const KernelGraph* original, int orig_k,
                               const KernelGraph* kernel, int kernel_k);

/* -------- Kernel Size Analysis (L4) -------- */
void kernel_analyze_quality(const KernelResult* r);
int  kernel_compute_size_bound(int k, const char* method);
void kernel_print_methods(void);
/* Given parameter k, compute theoretical upper bound on kernel size
   for the specified kernelization method. Returns number of vertices. */
int  kernel_size_bound_buss(int k);          /* Buss: k^2 + k vertices       */
int  kernel_size_bound_nt(int k);            /* Nemhauser-Trotter: 2k        */
int  kernel_size_bound_crown(int k);         /* Crown: 3k                    */
int  kernel_size_bound_sunflower(int k, int d);/* Sunflower for d-Hitting Set */
int  kernel_size_bound_feedback_vertex(int k);

#endif /* KERNELIZATION_H */