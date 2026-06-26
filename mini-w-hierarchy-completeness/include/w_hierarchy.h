#ifndef W_HIERARCHY_H
#define W_HIERARCHY_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* ================================================================
 * W-Hierarchy Completeness -- Parameterized Complexity Theory
 * Reference: Downey & Fellows, "Parameterized Complexity" (1999)
 *            Flum & Grohe, "Parameterized Complexity Theory" (2006)
 * ================================================================ */

typedef enum { INPUT_GATE = 0, AND_GATE = 1, OR_GATE = 2, NOT_GATE = 3, NAND_GATE = 4, XOR_GATE = 5 } GateType;

typedef struct {
    GateType type; int* inputs; int num_inputs; int output;
    int weft_contrib; int depth; int level;
} WGate;

typedef struct {
    WGate* gates; int num_gates; int capacity; int num_inputs;
    int num_outputs; int* output_gates; int depth; int weft;
    int param; bool t_normalized; bool monotone; int max_fanin; int num_large_ands;
} WCircuit;

typedef struct {
    int n, k, edges, max_degree; bool** adj; int* degree; bool directed;
} KCliqueInstance;

typedef struct {
    int n, k, edges; bool** adj; int* degree;
} KIndependentSetInstance;

typedef struct {
    int n, k, max_degree, min_degree; bool** adj; int* degree;
} KDominatingSetInstance;

typedef struct {
    int n, k, edges, max_degree; bool** adj; int* degree;
} KVertexCoverInstance;

typedef struct {
    int universe_size, num_sets, k; int** sets; int* set_sizes; int* element_freq;
} KSetCoverInstance;

typedef struct {
    WCircuit* circuit; int k, num_vars;
} KWeightedSATInstance;

typedef struct {
    int n, k, edges; bool** adj; int* degree;
} KPathInstance;

typedef struct {
    int n, k, edges; bool** adj; int* degree;
} KFeedbackVertexSetInstance;

typedef enum {
    FPT_CLASS = 0, W1_COMPLETE = 1, W1_HARD = 2, W2_COMPLETE = 3, W2_HARD = 4,
    W3_COMPLETE = 5, W3_HARD = 6, WSAT_COMPLETE = 7, WSAT_HARD = 8,
    XP_CLASS = 9, PARA_NP_HARD = 10, AW_STAR_COMPLETE = 11, W_TILDE_COMPLETE = 12
} WClass;

typedef struct {
    char* name; WClass complexity; int base_weft;
    char* typical_algo; double base_exponent;
    int kernel_size_k_exp; char* completeness_ref; char* lower_bound_ref;
} WClassification;

typedef struct {
    char* source_problem; char* target_problem; int target_weft;
    double (*param_bound)(double); double (*time_exp)(double); int reduction_id;
} FPTReduction;

typedef struct {
    int original_n, original_k, kernel_n, kernel_k;
    void* kernel_data; double reduction_ratio; char* technique; double time_taken_ms;
} ProblemKernel;

typedef struct {
    int num_bags, width, root; int** bags; int* bag_sizes; int* parent; int* children;
} TreeDecomposition;

typedef struct {
    int n, k, num_funcs; int** mapping; bool is_perfect; int seed;
} PerfectHashFamily;

typedef enum {
    MSO_VERTEX_VAR, MSO_EDGE_VAR, MSO_SET_VAR, MSO_VERTEX_ELEM, MSO_EDGE_ELEM,
    MSO_ADJ, MSO_INCID, MSO_EQ, MSO_NEQ, MSO_AND, MSO_OR, MSO_NOT,
    MSO_IMPLIES, MSO_IFF, MSO_EXISTS, MSO_FORALL, MSO_TRUE, MSO_FALSE
} MSOOperator;

typedef struct MSOFormula {
    MSOOperator op; struct MSOFormula* left; struct MSOFormula* right;
    int var_index; bool is_set; bool is_edge;
} MSOFormula;

/*
 * FUNCTION DECLARATIONS
 */

/* WCircuit (L3: Mathematical Structures) */
WCircuit* wc_create(int num_inputs);
void wc_free(WCircuit* wc);
int wc_add_gate(WCircuit* wc, GateType type, const int* inputs, int ni);
int wc_get_weft(const WCircuit* wc);
bool wc_evaluate(const WCircuit* wc, const bool* input);
void wc_set_output(WCircuit* wc, int gate_idx);
int wc_add_output(WCircuit* wc, int gate_idx);
bool wc_is_t_normalized(const WCircuit* wc, int t);
int wc_normalize(WCircuit* wc, int t);
int wc_count_large_ands(const WCircuit* wc);
int wc_max_fanin(const WCircuit* wc);
bool wc_is_monotone(const WCircuit* wc);
int wc_description_size(const WCircuit* wc);
WCircuit* wc_clone(const WCircuit* wc);
void wc_print(const WCircuit* wc);
int* wc_topological_order(const WCircuit* wc);
int wc_gate_weft_contrib(const WGate* gate);
bool wc_check_fpt_size(const WCircuit* wc, double (*f)(double), double c);
void wc_compute_depths(WCircuit* wc);
WCircuit* wc_build_weft_t_circuit(int num_inputs, int k, int t);
int wc_verify_weft_bound(const WCircuit* wc, int t);

/* k-CLIQUE -- W[1]-complete (L4, L6) */
KCliqueInstance* kclique_create(int n, int k);
void kclique_free(KCliqueInstance* inst);
void kclique_set_edge(KCliqueInstance* inst, int u, int v, bool val);
bool kclique_decision(const KCliqueInstance* inst);
bool kclique_verify(const KCliqueInstance* inst, const int* v, int sz);
int kclique_count(const KCliqueInstance* inst);
int* kclique_find_one(const KCliqueInstance* inst);
int kclique_min_k(const KCliqueInstance* inst);
int kclique_max_size(const KCliqueInstance* inst);
bool kclique_valid(const KCliqueInstance* inst);
int kclique_decision_count_ops(const KCliqueInstance* inst);
bool kclique_is_W1_complete(void);
void kclique_print(const KCliqueInstance* inst);

/* k-INDEPENDENT-SET -- W[1]-complete */
KIndependentSetInstance* kis_create(int n, int k);
void kis_free(KIndependentSetInstance* inst);
void kis_set_edge(KIndependentSetInstance* inst, int u, int v, bool val);
bool kis_decision(const KIndependentSetInstance* inst);
int* kis_find_one(const KIndependentSetInstance* inst);
int kis_size_max(const KIndependentSetInstance* inst);
KIndependentSetInstance* kclique_to_kis(const KCliqueInstance* ci);

/* k-DOMINATING-SET -- W[2]-complete (L4, L6) */
KDominatingSetInstance* kds_create(int n, int k);
void kds_free(KDominatingSetInstance* inst);
void kds_set_edge(KDominatingSetInstance* inst, int u, int v, bool val);
bool kds_decision(const KDominatingSetInstance* inst);
int* kds_find_one(const KDominatingSetInstance* inst);
bool kds_verify(const KDominatingSetInstance* inst, const int* ds, int sz);
int kds_min_k(const KDominatingSetInstance* inst);
bool kds_is_W2_complete(void);

/* k-VERTEX-COVER -- FPT (L5) */
KVertexCoverInstance* kvc_create(int n, int k);
void kvc_free(KVertexCoverInstance* inst);
void kvc_set_edge(KVertexCoverInstance* inst, int u, int v, bool val);
bool kvc_decision_bst(const KVertexCoverInstance* inst);
int* kvc_find_one(const KVertexCoverInstance* inst, int* sz_out);
int kvc_count_edges(const KVertexCoverInstance* inst);
bool kvc_decision_bruteforce(const KVertexCoverInstance* inst);
bool kvc_decision_greedy_maxdegree(const KVertexCoverInstance* inst, int* cov_sz);
ProblemKernel* kvc_buss_kernelization(const KVertexCoverInstance* inst);
ProblemKernel* kvc_crown_reduction(const KVertexCoverInstance* inst);
ProblemKernel* kvc_nt_kernel(const KVertexCoverInstance* inst);
int kvc_kernel_size_bound(int k, const char* method);
bool kvc_no_subquadratic_kernel(void);

/* k-SET-COVER -- W[2]-complete */
KSetCoverInstance* ksc_create(int u_sz, int n_sets, int k);
void ksc_free(KSetCoverInstance* inst);
void ksc_set_elements(KSetCoverInstance* inst, int si, const int* elems, int n);
bool ksc_decision_bruteforce(const KSetCoverInstance* inst);
bool ksc_greedy_approx(const KSetCoverInstance* inst, int* out_sets, int* out_cnt, double* ratio);
KSetCoverInstance* kds_to_ksc(const KDominatingSetInstance* ds);
bool ksc_is_W2_complete(void);

/* k-WEIGHTED-SAT -- W[P]-complete */
KWeightedSATInstance* kwsat_create(int num_vars, int k);
void kwsat_free(KWeightedSATInstance* inst);
bool kwsat_decision_bruteforce(const KWeightedSATInstance* inst);
bool kwsat_decision_circuit(const KWeightedSATInstance* inst);
int kwsat_count_solutions(const KWeightedSATInstance* inst);
bool kwsat_verify_WP_completeness(void);

/* k-PATH -- FPT */
KPathInstance* kpath_create(int n, int k);
void kpath_free(KPathInstance* inst);
void kpath_set_edge(KPathInstance* inst, int u, int v, bool val);
bool kpath_color_coding(const KPathInstance* inst);
bool kpath_dp_colored(const KPathInstance* inst, const int* coloring);
bool kpath_derandomized(const KPathInstance* inst);
int kpath_count_paths(const KPathInstance* inst);

/* k-FEEDBACK-VERTEX-SET -- FPT */
KFeedbackVertexSetInstance* kfvs_create(int n, int k);
void kfvs_free(KFeedbackVertexSetInstance* inst);
void kfvs_set_edge(KFeedbackVertexSetInstance* inst, int u, int v, bool val);
bool kfvs_decision_bst(const KFeedbackVertexSetInstance* inst);
bool kfvs_iterative_compression(const KFeedbackVertexSetInstance* inst);

/* W-hierarchy classification (L2) */
WClass w_classify(const char* problem_name);
int w_get_classification(const char* name, WClassification* out);
void w_print_hierarchy(void);
void w_print_classification(const WClassification* wc);
const char* w_class_name(WClass c);
int w_list_W1_complete(char*** names_out);
int w_list_W2_complete(char*** names_out);
bool w_reduces_to(const char* from, const char* to);
int w_verify_containment_chain(void);
bool w_hierarchy_is_proper(void);

/* Kernelization (L5) */
ProblemKernel* pk_create(void);
void pk_free(ProblemKernel* pk);
void pk_print(const ProblemKernel* pk);
int pk_polynomial_kernel_exists(const char* name);
bool pk_has_or_composition(const char* name);
bool pk_is_valid(const ProblemKernel* pk);

/* Perfect Hash Families (L5) */
PerfectHashFamily* phf_create(int n, int k);
void phf_free(PerfectHashFamily* phf);
bool phf_is_perfect(const PerfectHashFamily* phf);
int phf_color(const PerfectHashFamily* phf, int f, int v);
int phf_num_functions(int n, int k);
PerfectHashFamily* phf_explicit_construction(int n, int k);
bool phf_verify_property(const PerfectHashFamily* phf);

/* MSO Logic & Courcelle's Theorem (L8) */
MSOFormula* mso_create_atom(MSOOperator op);
MSOFormula* mso_create_binary(MSOOperator op, MSOFormula* l, MSOFormula* r);
MSOFormula* mso_create_quantifier(MSOOperator op, int var, MSOFormula* body);
MSOFormula* mso_create_set_atom(MSOOperator op, int var, int elem_var, bool is_edge);
void mso_free(MSOFormula* f);
void mso_print(const MSOFormula* f);
bool mso_is_mso2(const MSOFormula* f);
int mso_quantifier_depth(const MSOFormula* f);
MSOFormula* mso_build_vertex_cover(void);
MSOFormula* mso_build_dominating_set(void);
MSOFormula* mso_build_3colorability(void);
MSOFormula* mso_build_clique(int k);
MSOFormula* mso_build_independent_set(int k);

/* Tree decomposition (L8) */
TreeDecomposition* td_create_trivial(int n);
void td_free(TreeDecomposition* td);
int td_width(const TreeDecomposition* td);
bool td_is_valid(const TreeDecomposition* td, int n, bool** adj);
TreeDecomposition* td_make_nice(const TreeDecomposition* td);
bool courcelle_evaluate(const MSOFormula* phi, const TreeDecomposition* td, int n, bool** adj);

/* FPT Reductions (L2, L4) */
FPTReduction* fptr_create(const char* src, const char* tgt);
void fptr_free(FPTReduction* r);
bool fptr_verify(const FPTReduction* r, double k, double n);
FPTReduction* fptr_compose(const FPTReduction* r1, const FPTReduction* r2);
void fptr_print(const FPTReduction* r);
FPTReduction* fptr_clique_to_independent_set(void);
FPTReduction* fptr_dominating_to_setcover(void);
bool fptr_is_parameter_preserving(const FPTReduction* r);

/* ETH Lower Bounds (L9) */
bool eth_implies_W1_not_FPT(void);
bool seth_lower_bound_clique(int n, int k);
bool eth_lower_bound_dominating_set(int n, int k);

/* Utility */
bool** graph_complement(int n, bool** adj);
int popcount32(uint32_t x);
int popcount64(uint64_t x);
int enumerate_k_subsets(int n, int k, void (*cb)(const int*, int, void*), void* ctx);
bool is_k_subset_clique(int n, bool** adj, const int* subset, int k);
bool is_k_subset_independent(int n, bool** adj, const int* subset, int k);
bool is_dominating_set(int n, bool** adj, const int* dset, int dsize);
bool is_vertex_cover_set(int n, bool** adj, int edges, const int* vc, int sz);
void print_subset(const int* subset, int k);
void free_string_array(char** arr, int count);

#endif /* W_HIERARCHY_H */
