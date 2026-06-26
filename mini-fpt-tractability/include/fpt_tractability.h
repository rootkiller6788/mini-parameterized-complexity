#ifndef FPT_TRACTABILITY_H
#define FPT_TRACTABILITY_H

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/* ParamGraph is defined in this header below.
 * All other types (ParamInstance, FPTAlgorithmInfo, etc.)
 * are defined in fpt_core.h, included next. */
#include "fpt_core.h"

/* Forward declare ParamGraph before struct definition for self-reference */
typedef struct ParamGraph ParamGraph;

double fpt_fk_2k(int k);
double fpt_fk_1_618k(int k);
double fpt_fk_1_2738k(int k);
double fpt_fk_klogk(int k);
double fpt_fk_kk(int k);
double fpt_fk_factorial(int k);
double fpt_fk_22k(int k);

double fpt_poly_n1(int n);
double fpt_poly_n2(int n);
double fpt_poly_n3(int n);
double fpt_poly_nlogn(int n);
double fpt_poly_nk(int n, int k);

struct ParamGraph {
    int n, m, max_degree, min_degree;
    bool is_bipartite;
    int*  degrees;
    int** adj;
    int** adj_list;
    int*  coloring;
};

ParamGraph* pg_create(int n);
void        pg_free(ParamGraph* g);
void        pg_add_edge(ParamGraph* g, int u, int v);
bool        pg_has_edge(const ParamGraph* g, int u, int v);
int         pg_degree(const ParamGraph* g, int v);
int         pg_max_degree(const ParamGraph* g);
void        pg_compute_degrees(ParamGraph* g);
ParamGraph* pg_create_complete(int n);
ParamGraph* pg_create_cycle(int n);
ParamGraph* pg_create_grid(int rows, int cols);
ParamGraph* pg_create_random(int n, double edge_prob);
ParamGraph* pg_create_bipartite(int left, int right, double edge_prob);
void        pg_print(const ParamGraph* g);

ParamGraph* pg_copy(const ParamGraph* g);
ParamGraph* pg_induced_subgraph(const ParamGraph* g, const int* vertices, int nv);
ParamGraph* pg_remove_vertex(const ParamGraph* g, int v);
bool        pg_is_vertex_cover(const ParamGraph* g, const int* cover, int size);
bool        pg_is_independent_set(const ParamGraph* g, const int* set, int size);
bool        pg_is_clique(const ParamGraph* g, const int* set, int size);
bool        pg_is_dominating_set(const ParamGraph* g, const int* set, int size);
bool        pg_is_acyclic(const ParamGraph* g);
int         pg_maximum_matching_size(const ParamGraph* g);

typedef struct {
    int* vertices;
    int  size;
    int  capacity;
} VertexCoverSolution;

typedef struct {
    int* vertices;
    int  size;
    int  capacity;
} CliqueSolution;

typedef struct {
    int* vertices;
    int  size;
    int  capacity;
} DominatingSetSolution;

typedef struct {
    int* vertices;
    int  size;
    int  capacity;
} IndependentSetSolution;

typedef struct {
    int* vertices;
    int  size;
    int  capacity;
} FeedbackVertexSetSolution;

VertexCoverSolution*       vc_create(int capacity);
void                      vc_free(VertexCoverSolution* vc);
bool                      vc_is_valid(const ParamGraph* g, const VertexCoverSolution* vc);
void                      vc_print(const VertexCoverSolution* vc);
void                      vc_add_vertex(VertexCoverSolution* vc, int v);

CliqueSolution*            clique_create(int capacity);
void                       clique_free(CliqueSolution* cs);
bool                       clique_is_valid(const ParamGraph* g, const CliqueSolution* cs);
void                       clique_print(const CliqueSolution* cs);
void                       clique_add_vertex(CliqueSolution* cs, int v);

DominatingSetSolution*     ds_create(int capacity);
void                       ds_free(DominatingSetSolution* ds);
bool                       ds_is_valid(const ParamGraph* g, const DominatingSetSolution* ds);
void                       ds_print(const DominatingSetSolution* ds);
void                       ds_add_vertex(DominatingSetSolution* ds, int v);

IndependentSetSolution*    is_create(int capacity);
void                       is_free(IndependentSetSolution* is);
bool                       is_is_valid(const ParamGraph* g, const IndependentSetSolution* is);
void                       is_print(const IndependentSetSolution* is);
void                       is_add_vertex(IndependentSetSolution* is, int v);

FeedbackVertexSetSolution* fvs_create(int capacity);
void                       fvs_free(FeedbackVertexSetSolution* fvs);
bool                       fvs_is_valid(const ParamGraph* g, const FeedbackVertexSetSolution* fvs);
void                       fvs_print(const FeedbackVertexSetSolution* fvs);
void                       fvs_add_vertex(FeedbackVertexSetSolution* fvs, int v);

bool vc_bounded_search_tree(const ParamGraph* g, int k, VertexCoverSolution** out_solution);
bool vc_buss_kernel(const ParamGraph* g, int k, ParamGraph** out_kernel,
                    VertexCoverSolution** partial_cover);
bool vc_nemhauser_trotter_kernel(const ParamGraph* g, int k, ParamGraph** out_kernel,
                                  VertexCoverSolution** partial_cover);

typedef struct {
    int*  crown_vertices;
    int   crown_size;
    int*  head_vertices;
    int   head_size;
} CrownDecomposition;

CrownDecomposition* vc_find_crown(const ParamGraph* g);
void                crown_free(CrownDecomposition* cd);
bool                vc_crown_reduction(const ParamGraph* g, int k, ParamGraph** out_g,
                                        VertexCoverSolution** partial_cover);

bool kclique_bruteforce(const ParamGraph* g, int k, CliqueSolution** out_solution);
bool ds_branch(const ParamGraph* g, int k, DominatingSetSolution** out_solution);
bool is_bruteforce(const ParamGraph* g, int k, IndependentSetSolution** out_solution);
bool fvs_bounded_search(const ParamGraph* g, int k, FeedbackVertexSetSolution** out_solution);

typedef enum {
    PROBLEM_VERTEX_COVER,
    PROBLEM_CLIQUE,
    PROBLEM_INDEPENDENT_SET,
    PROBLEM_DOMINATING_SET,
    PROBLEM_FEEDBACK_VERTEX_SET,
    PROBLEM_HITTING_SET,
    PROBLEM_SET_COVER,
    PROBLEM_LONGEST_PATH,
    PROBLEM_STEINER_TREE,
    PROBLEM_HAMILTONIAN_PATH,
    PROBLEM_NUM
} ParamProblemID;

const char*     fpt_problem_name(ParamProblemID pid);
ParamGraph*     fpt_build_canonical_graph(ParamProblemID pid, int n, int k_guess);
void            fpt_print_w_hierarchy(void);
void            fpt_print_runtime_table(void);
void            param_hierarchy_print(void);

typedef enum {
    FPT_CLASS_FPT,
    FPT_CLASS_XP,
    FPT_CLASS_W1,
    FPT_CLASS_W2,
    FPT_CLASS_WP,
    FPT_CLASS_PARANP,
    FPT_CLASS_UNKNOWN
} FPTComplexityClass;

const char*      fpt_class_name(FPTComplexityClass cls);
FPTComplexityClass fpt_class_of(ParamProblemID pid);

int  fpt_min_int(int a, int b);
int  fpt_max_int(int a, int b);
void fpt_swap_int(int* a, int* b);
int  fpt_int_pow(int base, int exp);
long fpt_binomial(int n, int k);

#endif
