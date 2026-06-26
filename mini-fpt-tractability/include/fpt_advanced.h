#ifndef FPT_ADVANCED_H
#define FPT_ADVANCED_H
#include "fpt_tractability.h"

/* Advanced FPT techniques (L8) */
typedef struct {
    ParamGraph* g;
    int** dp_table;
    int num_states;
    int k;
} TreewidthDP;

TreewidthDP* twdp_create(ParamGraph* g, int k);
void twdp_free(TreewidthDP* dp);
int twdp_solve_vertex_cover(TreewidthDP* dp);
int twdp_solve_independent_set(TreewidthDP* dp);
int twdp_solve_dominating_set(TreewidthDP* dp);

typedef struct {
    int* set;
    int size;
    int k;
    int d;
} HittingSetInstance;

bool hs_sunflower_kernel(HittingSetInstance* hs, HittingSetInstance** kernel);
bool hs_has_sunflower(const HittingSetInstance* hs, int d, int** core, int* core_size);

typedef struct {
    double c;
    int k;
    int n;
    double time_bound;
} ETHBound;

ETHBound* eth_bound_create(double c, int k, int n);
void eth_bound_free(ETHBound* b);
bool eth_bound_is_feasible(const ETHBound* b);
void eth_bound_print(const ETHBound* b);

typedef struct {
    char* name;
    int (*lower_bound)(int n, int k);
    int (*upper_bound)(int n, int k);
    bool tight;
} KernelSizeBound;

KernelSizeBound* ksb_create(const char* name);
void ksb_free(KernelSizeBound* ksb);
void ksb_print(const KernelSizeBound* ksb);

int vc_best_kernel_upper(int n, int k);
int vc_best_kernel_lower(int n, int k);
int ds_best_kernel_upper(int n, int k);
int ds_best_kernel_lower(int n, int k);
int clique_best_kernel_upper(int n, int k);

typedef struct {
    ParamGraph* g;
    int* elimination_order;
    int width;
    int n;
} TreewidthCompute;

TreewidthCompute* twc_create(ParamGraph* g);
void twc_free(TreewidthCompute* twc);
int twc_min_degree_heuristic(TreewidthCompute* twc);
int twc_min_fill_in_heuristic(TreewidthCompute* twc);
int twc_exact_branch_and_bound(TreewidthCompute* twc, int target);
bool twc_verify_elimination_order(const TreewidthCompute* twc);

void fpt_advanced_print_reference(void);
#endif