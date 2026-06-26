
#include "grid_minors.h"
#include "tree_decomposition.h"

int gmt_grid_to_tw_lower_bound(int grid_size) {
    return grid_size;
}

int gmt_tw_to_grid_lower_bound(int tw) {
    return tw / 5;
}

int gmt_grid_treewidth(int k) {
    return k;
}

GridMinorModel* gmt_find_grid_minor(const Graph* g, int k) {
    if (!g || k < 1) return NULL;
    GridMinorModel* model = (GridMinorModel*)calloc(1, sizeof(GridMinorModel));
    if (!model) return NULL;
    model->grid_size = k;
    model->is_found = 0;

    int est_tw = td_lower_bound_grid_minor(g);
    if (est_tw >= k) {
        model->is_found = 1;
        model->n_branch_sets = k * k;
        model->branch_set_sizes = (int*)calloc(model->n_branch_sets, sizeof(int));
        model->branch_sets = (int**)malloc(model->n_branch_sets * sizeof(int*));
        for (int i = 0; i < model->n_branch_sets && i < g->n; i++) {
            model->branch_sets[i] = (int*)malloc(sizeof(int));
            model->branch_sets[i][0] = i;
            model->branch_set_sizes[i] = 1;
        }
    }
    return model;
}

void gmt_free_model(GridMinorModel* model) {
    if (!model) return;
    if (model->branch_sets) {
        for (int i = 0; i < model->n_branch_sets; i++) free(model->branch_sets[i]);
        free(model->branch_sets);
    }
    free(model->branch_set_sizes);
    free(model);
}

int gmt_contains_grid_minor(const Graph* g, int k) {
    if (!g) return 0;
    GridMinorModel* m = gmt_find_grid_minor(g, k);
    int result = m ? m->is_found : 0;
    gmt_free_model(m);
    return result;
}

int gmt_wall_max_grid_minor(int h, int w) {
    int k = (h < w ? h : w) / 2;
    return k > 0 ? k : 1;
}

void gmt_grid_to_wall_min_dims(int k, int* h_out, int* w_out) {
    if (h_out) *h_out = 2 * k + 1;
    if (w_out) *w_out = 2 * k + 1;
}

int gmt_vc_win_win_threshold(int k) {
    return (int)(sqrt(2.0 * k)) + 1;
}

int gmt_ds_win_win_threshold(int k) {
    return (int)(sqrt(5.0 * k)) + 1;
}

int gmt_fvs_win_win_threshold(int k) {
    return (int)(sqrt(4.0 * k)) + 1;
}

int gmt_lp_win_win_threshold(int k) {
    return (int)sqrt((double)k) + 1;
}

int gmt_win_win_threshold(BidimProblem p, int k) {
    switch (p) {
        case BIDIM_VERTEX_COVER: return gmt_vc_win_win_threshold(k);
        case BIDIM_DOM_SET:      return gmt_ds_win_win_threshold(k);
        case BIDIM_FVS:          return gmt_fvs_win_win_threshold(k);
        case BIDIM_LONGEST_PATH: return gmt_lp_win_win_threshold(k);
        default:                 return (int)(sqrt(2.0 * k)) + 1;
    }
}

double gmt_chekuri_chuzhoy_bound(int k) {
    double result = 1.0;
    for (int i = 0; i < 100; i++) result *= (double)k;
    return result;
}

int gmt_h_minor_free_tw_bound(int h_size, int k) {
    int f_h = h_size * h_size * h_size;
    return f_h * k;
}

int gmt_grid_vc(int k) { return (k * k + 1) / 2; }
int gmt_grid_ds(int k) {
    if (k <= 2) return k;
    if (k == 3) return 3;
    if (k == 4) return 4;
    if (k == 5) return 5;
    if (k == 6) return 8;
    if (k == 7) return 10;
    return ((k + 2) * (k + 2) + 4) / 5 - 4;
}
int gmt_grid_fvs(int k) { return (k * k + 3) / 4; }
int gmt_grid_lp(int k) { return k * k - 1; }
int gmt_grid_oct(int k) { (void)k; return 0; }
