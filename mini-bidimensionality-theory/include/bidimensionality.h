#ifndef BIDIMENSIONALITY_H
#define BIDIMENSIONALITY_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/* ================================================================
 * L1: Core Definitions — Bidimensionality Theory (Demaine et al. 2004)
 *
 * A parameterized graph problem Π is minor-bidimensional iff:
 *   1. Π is closed under taking minors
 *   2. The parameter value on a k×k grid is Ω(k²)
 *
 * Contraction-bidimensional: same but closed under edge contractions.
 * ================================================================ */

/* ---------- L3: Math Structures — Graph representations ---------- */
typedef struct {
    int n, m;
    int** adj;
    int* degree;
    int genus;
    int is_planar;
} Graph;

typedef struct {
    int rows, cols, n;
    int** grid;
    int* vertex_map;
    int* branch_set;
    int* branch_sizes;
} GridMinor;

typedef struct {
    int height, width, n;
    int** adj;
    int* layer;
} WallGraph;

typedef enum { MINOR_DELETE_EDGE, MINOR_DELETE_VERTEX, MINOR_CONTRACT_EDGE } MinorOperation;

typedef struct { MinorOperation op; int u, v; } MinorStep;

typedef struct {
    int n_steps;
    MinorStep* steps;
    Graph* result;
    int* vertex_map;
} MinorModel;

typedef enum {
    BIDIM_VERTEX_COVER, BIDIM_DOM_SET, BIDIM_FVS,
    BIDIM_LONGEST_PATH, BIDIM_CLIQUE, BIDIM_INDEP_SET,
    BIDIM_CONNECTED_VC, BIDIM_CYCLE_PACKING, BIDIM_MIN_BISECTION,
    BIDIM_ODD_CYCLE_TRANSVERSAL, BIDIM_FEEDBACK_ARC_SET, BIDIM_DIRECTED_FVS
} BidimProblem;

typedef enum {
    BIDIM_MINOR_CLOSED, BIDIM_CONTRACTION_CLOSED,
    BIDIM_NEITHER, BIDIM_BOTH
} BidimClosureType;

typedef struct {
    int c;
    double grid_coeff;
    int is_bidimensional;
    BidimClosureType closure;
} BidimBound;

typedef struct {
    BidimProblem problem;
    Graph* graph;
    int k;
    int* solution;
    int solution_size;
    double time_bound;
} BidimInstance;

/* Graph CRUD */
Graph*     graph_create(int n, int genus);
void       graph_free(Graph* g);
void       graph_add_edge(Graph* g, int u, int v);
void       graph_remove_edge(Graph* g, int u, int v);
void       graph_remove_vertex(Graph* g, int v);
void       graph_contract_edge(Graph* g, int u, int v);
Graph*     graph_copy(const Graph* g);
int        graph_max_degree(const Graph* g);
int        graph_min_degree(const Graph* g);
int        graph_vertex_cover_number_lower_bound(const Graph* g);
int        graph_is_planar_check(const Graph* g);

/* Grid minor ops */
GridMinor* gm_create(int rows, int cols);
void       gm_free(GridMinor* gm);
int        gm_size(const GridMinor* gm);
int        gm_vertex_cover_number(const GridMinor* gm);
int        gm_dominating_set_number(const GridMinor* gm);
int        gm_longest_path_number(const GridMinor* gm);
int        gm_fvs_number(const GridMinor* gm);
int        gm_odd_cycle_transversal_number(const GridMinor* gm);
int        gm_feedback_arc_set_number(const GridMinor* gm);
void       gm_delete_vertex(GridMinor* gm, int r, int c);
void       gm_contract_edge(GridMinor* gm, int r, int c, int nr, int nc);

/* Wall graph */
WallGraph* wg_create(int height, int width);
void       wg_free(WallGraph* w);
int        wg_size(const WallGraph* w);
GridMinor* wg_extract_grid_minor(const WallGraph* w);

/* Minor model */
MinorModel* mm_create(void);
void        mm_free(MinorModel* mm);
void        mm_add_step(MinorModel* mm, MinorOperation op, int u, int v);
Graph*      mm_apply(const MinorModel* mm, const Graph* g);

/* Bidimensionality classification */
int         bidim_is_minor_bidimensional(BidimProblem p);
int         bidim_is_contraction_bidimensional(BidimProblem p);
int         bidim_is_bidimensional(BidimProblem p);
BidimClosureType bidim_closure_type(BidimProblem p);
const char* bidim_problem_name(BidimProblem p);

/* Grid lower bounds */
int  bidim_grid_vertex_cover_lb(int grid_size);
int  bidim_grid_dominating_set_lb(int grid_size);
int  bidim_grid_fvs_lb(int grid_size);
int  bidim_grid_longest_path_lb(int grid_size);
int  bidim_grid_odd_cycle_transversal_lb(int grid_size);
int  bidim_grid_feedback_arc_set_lb(int grid_size);
int  bidim_grid_generic_lb(BidimProblem p, int grid_size);

/* Subexponential bounds */
int    bidim_subexponential_bound(int k);
double bidim_subexponential_base(int k, double base);
int    bidim_treewidth_threshold(int k, BidimProblem p);

/* Win-win solver */
int  bidim_solve(BidimInstance* inst);
void bidim_print_theory(void);
int  bidim_shortcut_threshold(BidimProblem p);

BidimInstance* bidim_instance_create(BidimProblem p, Graph* g, int k);
void           bidim_instance_free(BidimInstance* inst);

#endif