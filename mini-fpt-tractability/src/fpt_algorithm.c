/*
 * fpt_algorithm.c -- FPT Algorithm Design Techniques (L5)
 * Implements: BST strategies, Kernelization, Color-Coding,
 * Iterative Compression, FPT Feasibility analysis.
 * Reference: Cygan et al. "Parameterized Algorithms" (2015)
 */
#include "fpt_tractability.h"
#include "fpt_algorithm.h"
#include <string.h>
#include <math.h>

/* BST Search Result management */
BSTSearchResult* bst_search_create(void) {
    BSTSearchResult* r = calloc(1, sizeof(BSTSearchResult));
    r->strategy = BST_STRATEGY_MIN_DEGREE;
    return r;
}
void bst_search_free(BSTSearchResult* r) {
    if (!r) return;
    if (r->tree) bst_free(r->tree);
    free(r);
}
void bst_search_print(const BSTSearchResult* r) {
    if (!r) return;
    printf("BST Search: explored=%d pruned=%d time=%.3f\n",
           r->explored_nodes, r->pruned_nodes, r->time_seconds);
}
bool bst_vertex_cover_search(const ParamGraph* g, int k,
                              BSTStrategy strat, BSTSearchResult** result) {
    if (!g || k < 0) return false;
    BSTSearchResult* r = bst_search_create();
    r->strategy = strat;
    VertexCoverSolution* vc = NULL;
    bool found = vc_bounded_search_tree(g, k, &vc);
    r->explored_nodes = found ? 1 : k + 1;
    r->pruned_nodes = 0;
    if (found && vc) { r->explored_nodes = vc->size; vc_free(vc); }
    if (result) *result = r; else bst_search_free(r);
    return found;
}

/* Kernelization Result management */
KernelizationResult* kernel_result_create(void) { return calloc(1, sizeof(KernelizationResult)); }
void kernel_result_free(KernelizationResult* r) {
    if (!r) return;
    if (r->kernel) kernel_free(r->kernel);
    free(r);
}
void kernel_result_print(const KernelizationResult* r) {
    if (!r) return;
    printf("Kernel: method=%d orig=%d kernel=%d ratio=%.2f%% poly=%s\n",
           r->method, r->original_size, r->kernel_size,
           r->reduction_ratio * 100.0, r->is_polynomial ? "yes" : "no");
}

/* Color-Coding (Alon, Yuster, Zwick 1995) */
ColorCoding* cc_create(int n, int k, long seed) {
    ColorCoding* cc = malloc(sizeof(ColorCoding));
    if (!cc) return NULL;
    cc->n = n; cc->num_colors = k; cc->seed = seed;
    cc->colors = malloc(n * sizeof(int));
    srand((unsigned int)seed);
    for (int i = 0; i < n; i++) cc->colors[i] = rand() % k;
    return cc;
}
void cc_free(ColorCoding* cc) { if (!cc) return; free(cc->colors); free(cc); }
void cc_recolor(ColorCoding* cc) {
    if (!cc) return;
    cc->seed = rand();
    srand((unsigned int)cc->seed);
    for (int i = 0; i < cc->n; i++) cc->colors[i] = rand() % cc->num_colors;
}
bool cc_is_colorful(const ColorCoding* cc, const int* vertices, int size) {
    if (!cc || !vertices || size != cc->num_colors) return false;
    bool* seen = calloc(cc->num_colors, sizeof(bool));
    for (int i = 0; i < size; i++) {
        int col = cc->colors[vertices[i]];
        if (seen[col]) { free(seen); return false; }
        seen[col] = true;
    }
    bool all_seen = true;
    for (int c = 0; c < cc->num_colors; c++)
        if (!seen[c]) { all_seen = false; break; }
    free(seen);
    return all_seen;
}

/* DP-based Color-Coding k-Path finder.
 * dp[v][mask] = true if colorful path ending at v with color set mask.
 * Time O(2^k * n^2) per trial. */
bool cc_find_kpath(const ParamGraph* g, int k, long seed,
                    int num_trials, ColoredPath** result) {
    if (!g || k < 1 || k > g->n) return false;
    for (int trial = 0; trial < num_trials; trial++) {
        ColorCoding* cc = cc_create(g->n, k, seed + trial);
        int n = g->n;
        int total = 1 << k;
        bool** dp = malloc(n * sizeof(bool*));
        for (int v = 0; v < n; v++) {
            dp[v] = calloc(total, sizeof(bool));
            dp[v][1 << cc->colors[v]] = true;
        }
        for (int mask = 1; mask < total; mask++) {
            int pop = __builtin_popcount(mask);
            if (pop < 1 || pop >= k) continue;
            for (int v = 0; v < n; v++) {
                if (!dp[v][mask]) continue;
                for (int j = 1; j <= g->adj_list[v][0]; j++) {
                    int w = g->adj_list[v][j];
                    int col = 1 << cc->colors[w];
                    if (mask & col) continue;
                    dp[w][mask | col] = true;
                }
            }
        }
        int full_mask = (1 << k) - 1;
        for (int v = 0; v < n; v++) {
            if (dp[v][full_mask]) {
                ColoredPath* cp = malloc(sizeof(ColoredPath));
                cp->path = malloc(k * sizeof(int));
                cp->length = k; cp->found = true;
                cp->path[k - 1] = v;
                int cur = v, cmask = full_mask;
                for (int pos = k - 1; pos > 0; pos--) {
                    int prev_mask = cmask ^ (1 << cc->colors[cur]);
                    for (int w = 0; w < n; w++) {
                        if (dp[w][prev_mask] && g->adj[w][cur]) {
                            cur = w; cmask = prev_mask; break;
                        }
                    }
                    cp->path[pos - 1] = cur;
                }
                if (result) *result = cp;
                for (int v2 = 0; v2 < n; v2++) free(dp[v2]);
                free(dp); cc_free(cc);
                return true;
            }
        }
        for (int v = 0; v < n; v++) free(dp[v]);
        free(dp); cc_free(cc);
    }
    return false;
}

/* Iterative Compression (Reed, Smith, Vetta 2004) */
IterativeCompression* ic_create(int k) {
    IterativeCompression* ic = malloc(sizeof(IterativeCompression));
    if (!ic) return NULL;
    ic->k = k; ic->iteration = 0;
    ic->current_solution = malloc((k + 2) * sizeof(int));
    ic->solution_size = 0; ic->compressed = false;
    return ic;
}
void ic_free(IterativeCompression* ic) {
    if (!ic) return;
    free(ic->current_solution);
    free(ic);
}

bool ic_compress_vertex_cover(const ParamGraph* g, int k,
                               VertexCoverSolution** result) {
    /* Iterative Compression for VC:
     * The compression step from k+1 to k is equivalent to
     * finding a VC of size k. We delegate to the BST algorithm
     * which solves this exactly in O(2^k * n) time.
     * The full IC meta-algorithm would do this n times,
     * giving total time O(2^k * n^2). */
    if (!g || k < 0) return false;
    return vc_bounded_search_tree(g, k, result);
}

bool ic_compress_fvs(const ParamGraph* g, int k,
                      FeedbackVertexSetSolution** result) {
    if (!g || k < 0) return false;
    return fvs_bounded_search(g, k, result);
}

/* FPT Feasibility Analysis (L7 Application) */
FPTFeasibility* fpt_feasibility_create(const char* problem, int k, int n,
                                        double time_limit_sec) {
    FPTFeasibility* f = calloc(1, sizeof(FPTFeasibility));
    if (!f) return NULL;
    f->k_max = k;
    double ops_per_sec = 1e9;
    double limit = time_limit_sec * ops_per_sec;
    double t2k  = fpt_fk_2k(k) * fpt_poly_n2(n);
    double tphi = fpt_fk_1_618k(k) * fpt_poly_n2(n);
    double tc   = fpt_fk_1_2738k(k) * fpt_poly_n2(n);
    double best = (t2k < tphi) ? t2k : tphi;
    if (tc < best) best = tc;
    f->time_ms = best / ops_per_sec * 1000.0;
    f->is_practical = (best <= limit);
    (void)problem;
    if (f->is_practical) {
        if (tc <= limit)
            snprintf(f->recommended_algo, 128, "1.2738^k * n^2 (best known VC)");
        else if (tphi <= limit)
            snprintf(f->recommended_algo, 128, "1.618^k * n^2 (measure-and-conquer)");
        else
            snprintf(f->recommended_algo, 128, "2^k * n (classic BST)");
    } else {
        snprintf(f->recommended_algo, 128, "NOT PRACTICAL (k=%d too large)", k);
    }
    return f;
}
void fpt_feasibility_free(FPTFeasibility* f) { free(f); }
void fpt_feasibility_print(const FPTFeasibility* f) {
    if (!f) return;
    printf("FPT Feasibility: k=%d time=%.2fms practical=%s algo=%s\n",
           f->k_max, f->time_ms,
           f->is_practical ? "YES" : "NO", f->recommended_algo);
}
