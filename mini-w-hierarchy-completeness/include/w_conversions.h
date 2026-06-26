#ifndef W_CONVERSIONS_H
#define W_CONVERSIONS_H
#include "w_hierarchy.h"

/*
 * w_conversions.h -- Parameterized Problem Conversions (L2, L4)
 *
 * Fpt-reductions between canonical W-hierarchy problems.
 * Each conversion demonstrates a specific reduction technique:
 * - Complement graph (CLIQUE <-> INDEPENDENT-SET)
 * - Closed neighborhood (DOMINATING-SET -> SET-COVER)
 * - Incidence graph (VERTEX-COVER -> DOMINATING-SET)
 * - Clause gadget (3SAT -> VERTEX-COVER)
 */

/* Standard fpt-reductions */
FPTReduction* fptr_create_standard(const char* name);

/* Problem-to-problem instance conversions with complexity analysis */
typedef struct {
    char* from_problem;
    char* to_problem;
    int   param_mapping;      /* k' = param_mapping(k) */
    double time_complexity;   /* O(n^{time_complexity}) for reduction */
    bool  preserves_weft;     /* Does reduction preserve W-hierarchy level? */
    char* technique;          /* Reduction technique */
} ConversionInfo;

ConversionInfo* conv_info_create(const char* from, const char* to);
void conv_info_free(ConversionInfo* ci);
void conv_print_info(const ConversionInfo* ci);

/* FPT membership verification */
bool verify_fpt_algorithm(const char* name, int n, int k);

/* W-hierarchy level comparison */
int  compare_w_levels(WClass a, WClass b);
bool is_w_level_comparable(WClass a, WClass b);

/* Parameter analysis */
double estimate_parameter_growth(const char* problem, int k);
int    optimal_parameter_choice(const char* problem, int n);

#endif /* W_CONVERSIONS_H */

/* Extended conversion declarations */
double compute_xp_exponent(const char* problem, int k);
int w_class_to_weft(WClass c);
void print_reduction_chain(const char* problem);
bool demonstrate_hierarchy_separation(const char* p1, const char* p2);
bool is_courcelle_applicable(const char* problem);
void count_problems_by_level(int* fpt, int* w1, int* w2, int* wp);
bool is_in_fpt_sweet_spot(const char* problem);
int fpt_efficiency_score(const char* problem, int k);

/* Additional graph utility functions */
bool** generate_random_graph(int n, double p, unsigned int seed);
void free_adj_matrix(int n, bool** adj);
double graph_density(int n, bool** adj);
int graph_degeneracy(int n, bool** adj);
bool is_fpt_by_structural_param(const char* problem, const char* param);
int brute_force_threshold(const char* problem, int n);
