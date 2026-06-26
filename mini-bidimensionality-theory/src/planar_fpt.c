
#include "planar_fpt.h"
#include "grid_minors.h"

WinWinDecision* pfpt_make_decision(const Graph* g, BidimProblem p, int k) {
    if (!g) return NULL;
    WinWinDecision* dec = (WinWinDecision*)calloc(1, sizeof(WinWinDecision));
    if (!dec) return NULL;

    dec->treewidth = td_upper_bound_elimination(g);
    dec->grid_size = td_lower_bound_grid_minor(g);
    int threshold = gmt_win_win_threshold(p, k);

    if (dec->treewidth >= threshold) {
        dec->use_dp = 0;
        int gs = dec->grid_size > 0 ? dec->grid_size : (int)sqrt((double)k);
        int grid_lb = bidim_grid_generic_lb(p, gs);
        if (grid_lb > k) {
            dec->shortcut_answer = 0;
            dec->shortcut_cost = -1;
        } else {
            dec->shortcut_answer = 1;
            dec->shortcut_cost = grid_lb;
        }
    } else {
        dec->use_dp = 1;
        dec->shortcut_answer = -1;
        dec->shortcut_cost = -1;
    }
    return dec;
}

void pfpt_free_decision(WinWinDecision* dec) { free(dec); }

PlanarFPTResult* pfpt_vertex_cover(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_VERTEX_COVER; res->k = k;
    res->running_time = bidim_subexponential_base(k, 2.0) * g->n;

    WinWinDecision* dec = pfpt_make_decision(g, BIDIM_VERTEX_COVER, k);
    if (dec->use_dp) {
        TreeDecomposition* td = td_create_from_elimination(g, dec->treewidth);
        if (td) {
            TreeDecomposition* nice = td_convert_to_nice(td);
            if (nice) {
                int* sol = NULL;
                res->optimal_value = td_dp_vertex_cover(nice, &sol);
                if (sol) {
                    res->solution = (int*)malloc(g->n * sizeof(int));
                    memcpy(res->solution, sol, g->n * sizeof(int));
                    free(sol);
                }
                td_free(nice);
            }
            td_free(td);
        }
    } else {
        res->used_shortcut = 1;
        res->tw_at_shortcut = dec->treewidth;
        res->optimal_value = dec->shortcut_cost;
    }
    res->running_time = bidim_subexponential_base(k, 2.0) * g->n;
    pfpt_free_decision(dec);
    return res;
}

PlanarFPTResult* pfpt_dominating_set(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_DOM_SET; res->k = k;

    WinWinDecision* dec = pfpt_make_decision(g, BIDIM_DOM_SET, k);
    if (dec->use_dp) {
        TreeDecomposition* td = td_create_from_elimination(g, dec->treewidth);
        if (td) {
            int* sol = NULL;
            res->optimal_value = td_dp_dominating_set(td, &sol);
            if (sol) {
                res->solution = (int*)malloc(g->n * sizeof(int));
                memcpy(res->solution, sol, g->n * sizeof(int));
                free(sol);
            }
            td_free(td);
        }
    } else {
        res->used_shortcut = 1;
        res->tw_at_shortcut = dec->treewidth;
        res->optimal_value = dec->shortcut_cost;
    }
    res->running_time = bidim_subexponential_base(k, 3.0) * g->n;
    pfpt_free_decision(dec);
    return res;
}

PlanarFPTResult* pfpt_feedback_vertex_set(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_FVS; res->k = k;

    WinWinDecision* dec = pfpt_make_decision(g, BIDIM_FVS, k);
    if (dec->use_dp) {
        TreeDecomposition* td = td_create_from_elimination(g, dec->treewidth);
        if (td) {
            int* sol = NULL;
            res->optimal_value = td_dp_fvs(td, &sol);
            if (sol) {
                res->solution = (int*)malloc(g->n * sizeof(int));
                memcpy(res->solution, sol, g->n * sizeof(int));
                free(sol);
            }
            td_free(td);
        }
    } else {
        res->used_shortcut = 1;
        res->tw_at_shortcut = dec->treewidth;
        res->optimal_value = dec->shortcut_cost;
    }
    res->running_time = bidim_subexponential_base(k, 4.0) * g->n;
    pfpt_free_decision(dec);
    return res;
}

PlanarFPTResult* pfpt_longest_path(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_LONGEST_PATH; res->k = k;

    WinWinDecision* dec = pfpt_make_decision(g, BIDIM_LONGEST_PATH, k);
    if (dec->use_dp) {
        TreeDecomposition* td = td_create_from_elimination(g, dec->treewidth);
        if (td) {
            int* sol = NULL;
            res->optimal_value = td_dp_longest_path(td, k, &sol);
            if (sol) {
                res->solution = (int*)malloc(g->n * sizeof(int));
                memcpy(res->solution, sol, g->n * sizeof(int));
                free(sol);
            }
            td_free(td);
        }
    } else {
        res->used_shortcut = 1;
        res->tw_at_shortcut = dec->treewidth;
        res->optimal_value = dec->shortcut_cost;
    }
    res->running_time = pow(2.0, sqrt((double)k)) * g->n;
    pfpt_free_decision(dec);
    return res;
}

PlanarFPTResult* pfpt_k_path(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_LONGEST_PATH; res->k = k;

    TreeDecomposition* td = td_create_from_elimination(g, td_upper_bound_elimination(g));
    if (td) {
        int* sol = NULL;
        res->optimal_value = td_dp_longest_path(td, k, &sol);
        if (sol) {
            res->solution = (int*)malloc(g->n * sizeof(int));
            memcpy(res->solution, sol, g->n * sizeof(int));
            free(sol);
        }
        td_free(td);
    }
    res->running_time = pow(2.0, sqrt((double)k)) * g->n * g->n;
    return res;
}

PlanarFPTResult* pfpt_odd_cycle_transversal(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_ODD_CYCLE_TRANSVERSAL; res->k = k;
    res->optimal_value = 0;
    res->running_time = pow(2.0, sqrt((double)k)) * g->n;
    return res;
}

PlanarFPTResult* pfpt_cycle_packing(const Graph* g, int k) {
    if (!g) return NULL;
    PlanarFPTResult* res = (PlanarFPTResult*)calloc(1, sizeof(PlanarFPTResult));
    if (!res) return NULL;
    res->problem = BIDIM_CYCLE_PACKING; res->k = k;
    res->optimal_value = 0;
    res->running_time = pow(2.0, sqrt((double)k)) * g->n * g->n;
    return res;
}

PlanarFPTResult* pfpt_solve_bidimensional(const Graph* g, BidimProblem p, int k) {
    if (!g) return NULL;
    switch (p) {
        case BIDIM_VERTEX_COVER: return pfpt_vertex_cover(g, k);
        case BIDIM_DOM_SET:      return pfpt_dominating_set(g, k);
        case BIDIM_FVS:          return pfpt_feedback_vertex_set(g, k);
        case BIDIM_LONGEST_PATH: return pfpt_longest_path(g, k);
        default: return NULL;
    }
}

void pfpt_free_result(PlanarFPTResult* res) {
    if (!res) return;
    free(res->solution);
    free(res);
}

double pfpt_subexponential_constant(BidimProblem p) {
    switch (p) {
        case BIDIM_VERTEX_COVER: return 2.0;
        case BIDIM_DOM_SET:      return 3.0;
        case BIDIM_FVS:          return 4.0;
        case BIDIM_LONGEST_PATH: return 1.0;
        default:                 return 2.0;
    }
}

int pfpt_is_subexponential_on_planar(BidimProblem p) {
    return bidim_is_bidimensional(p) ? 1 : 0;
}

int pfpt_on_h_minor_free(BidimProblem p, int h_size) {
    if (!bidim_is_bidimensional(p)) return 0;
    (void)h_size;
    return 1;
}

double pfpt_eppstein_bound(BidimProblem p, int k) {
    if (!bidim_is_bidimensional(p)) return -1.0;
    return pow(2.0, sqrt((double)k));
}
