#include "kernelization.h"
#include "kernel_graph.h"
#include "crown_reduction.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================================
 * L2: General Kernelization Framework
 * ============================================================================
 * KERNELIZATION (Downey-Fellows 1999):
 * A kernelization algorithm for (L,kappa) is a poly-time function
 * K: Sigma* x N -> Sigma* x N such that:
 *   1. (x,k) in L iff K(x,k) = (x',k') in L (correctness)
 *   2. |x'| + k' <= f(k) for some computable f (size bound)
 * POLYNOMIAL KERNEL: f(k) = O(k^c) for constant c.
 *
 * SAFE REDUCTION RULE: (G,k) -> (G',k') preserves YES/NO status.
 *
 * Reference: Downey & Fellows (1999), "Parameterized Complexity", Ch.3
 *            Cygan et al. (2015), "Parameterized Algorithms", Ch.2
 * ============================================================================ */

/* Apply a single safe reduction rule. Returns true if applied. */
bool kernel_apply_safe_rule(KernelGraph* g, int* k, ReductionRuleType rule) {
    if (!g || !k) return false;
    switch (rule) {
        case RULE_HIGH_DEGREE: {
            bool applied = false;
            for (int v = 0; v < g->n; v++) {
                if (!g->active[v] || g->in_cover[v]) continue;
                if (g->degrees[v] > *k) {
                    g->in_cover[v] = true;
                    kg_remove_vertex(g, v);
                    (*k)--;
                    applied = true;
                    if (*k < 0) return false;
                }
            }
            return applied;
        }
        case RULE_DEGREE_ONE: {
            bool applied = false;
            for (int v = 0; v < g->n; v++) {
                if (!g->active[v] || g->in_cover[v]) continue;
                if (g->degrees[v] != 1) continue;
                int nb = -1;
                for (int j = 1; j <= g->adj_list[v][0]; j++)
                    if (g->active[g->adj_list[v][j]]) {
                        nb = g->adj_list[v][j]; break;
                    }
                if (nb < 0) continue;
                g->in_cover[nb] = true;
                kg_remove_vertex(g, nb);
                kg_remove_vertex(g, v);
                if (*k > 0) (*k)--;
                applied = true;
            }
            return applied;
        }
        case RULE_ISOLATED_VERTEX: {
            bool applied = false;
            for (int v = 0; v < g->n; v++) {
                if (!g->active[v]) continue;
                if (g->degrees[v] == 0) {
                    kg_remove_vertex(g, v); applied = true;
                }
            }
            return applied;
        }
        default: return false;
    }
}

/* Extract kernel subgraph from graph after reduction.
   Only active vertices are kept, mapped to contiguous IDs. */
KernelGraph* kernel_extract(const KernelGraph* g, int* new_to_old) {
    if (!g) return NULL;
    int n_active = kg_count_active_vertices(g);
    if (n_active == 0) {
        KernelGraph* empty = kg_create(1);
        if (empty) empty->active[0] = false;
        return empty;
    }
    int* old_to_new = calloc(g->n, sizeof(int));
    for (int i = 0; i < g->n; i++) old_to_new[i] = -1;
    int idx = 0;
    for (int v = 0; v < g->n; v++)
        if (g->active[v]) {
            old_to_new[v] = idx;
            if (new_to_old) new_to_old[idx] = g->vertex_label[v];
            idx++;
        }
    KernelGraph* kernel = kg_create(n_active);
    if (!kernel) { free(old_to_new); return NULL; }
    for (int v = 0; v < g->n; v++)
        if (old_to_new[v] >= 0)
            kernel->vertex_label[old_to_new[v]] = g->vertex_label[v];
    for (int u = 0; u < g->n; u++) {
        if (old_to_new[u] < 0) continue;
        for (int v = u + 1; v < g->n; v++) {
            if (old_to_new[v] < 0) continue;
            if (g->adj[u][v])
                kg_add_edge(kernel, old_to_new[u], old_to_new[v]);
        }
    }
    kg_compute_degrees(kernel);
    free(old_to_new);
    return kernel;
}

/* Compute reduction ratio: |kernel| / |original|. */
double kernel_reduction_ratio(int orig_n, int kernel_n) {
    if (orig_n <= 0) return 1.0;
    return (double)kernel_n / (double)orig_n;
}

/* Verify kernel satisfies theoretical size bound. */
bool kernel_verify_size_bound(const KernelGraph* kernel, int kernel_k,
                              const char* method) {
    if (!kernel || !method) return false;
    int bound = kernel_compute_size_bound(kernel_k, method);
    return kg_count_active_vertices(kernel) <= bound;
}

/* ---- L2: Reduction Rule Trace ---- */
#define MAX_TRACE 10000
typedef struct {
    ReductionRuleType rule;
    int iteration, vertices_before, vertices_after;
} ReductionTraceEntry;

typedef struct {
    ReductionTraceEntry entries[MAX_TRACE];
    int count;
} ReductionTrace;

ReductionTrace* rt_create(void) {
    return calloc(1, sizeof(ReductionTrace));
}

void rt_free(ReductionTrace* rt) { free(rt); }

void rt_add(ReductionTrace* rt, ReductionRuleType rule, int iter,
            int before, int after) {
    if (!rt || rt->count >= MAX_TRACE) return;
    rt->entries[rt->count].rule = rule;
    rt->entries[rt->count].iteration = iter;
    rt->entries[rt->count].vertices_before = before;
    rt->entries[rt->count].vertices_after = after;
    rt->count++;
}

void rt_print(const ReductionTrace* rt) {
    if (!rt) return;
    printf("Reduction Trace (%d steps):\n", rt->count);
    const char* names[] = {"DEGREE_ONE","HIGH_DEGREE","ISOLATED",
        "DEGREE_TWO_FOLD","CLEAN_UP","CROWN","NT_LP","SUNFLOWER","BROADCAST"};
    int show = rt->count < 20 ? rt->count : 20;
    for (int i = 0; i < show; i++)
        printf("  [%d] %s: %d -> %d vertices\n",
               rt->entries[i].iteration, names[rt->entries[i].rule],
               rt->entries[i].vertices_before,
               rt->entries[i].vertices_after);
    if (rt->count > 20) printf("  ... (%d more)\n", rt->count - 20);
}

/* ---- L5: Exhaustive Rule Application with Tracing ---- */
bool kernel_reduce_with_trace(KernelGraph* g, int* k, KernelGraph** kernel,
                              ReductionTrace* rt) {
    if (!g || !k || !kernel) return false;
    KernelGraph* wg = kg_clone(g);
    if (!wg) return false;
    int wk = *k;
    bool changed = true;
    int iteration = 0;

    while (changed && iteration < 10000 && wk >= 0) {
        changed = false;
        iteration++;
        int before = kg_count_active_vertices(wg);

        if (kernel_apply_safe_rule(wg, &wk, RULE_HIGH_DEGREE)) {
            if (rt) rt_add(rt, RULE_HIGH_DEGREE, iteration, before,
                          kg_count_active_vertices(wg));
            changed = true; continue;
        }
        if (kernel_apply_safe_rule(wg, &wk, RULE_DEGREE_ONE)) {
            if (rt) rt_add(rt, RULE_DEGREE_ONE, iteration, before,
                          kg_count_active_vertices(wg));
            changed = true; continue;
        }
        if (kernel_apply_safe_rule(wg, &wk, RULE_ISOLATED_VERTEX)) {
            if (rt) rt_add(rt, RULE_ISOLATED_VERTEX, iteration, before,
                          kg_count_active_vertices(wg));
            changed = true; continue;
        }
    }

    if (wk < 0) { kg_free(wg); return false; }
    *kernel = kernel_extract(wg, NULL);
    *k = wk;
    kg_free(wg);
    return true;
}

/* ---- L2: Instance Classification ---- */
typedef enum { INSTANCE_YES, INSTANCE_NO, INSTANCE_UNKNOWN } InstanceClass;

InstanceClass kernel_classify_instance(const KernelGraph* g, int k) {
    if (!g) return INSTANCE_UNKNOWN;
    if (k < 0) return INSTANCE_NO;
    if (g->m == 0) return INSTANCE_YES;
    Matching* m = match_greedy(g);
    if (!m) return INSTANCE_UNKNOWN;
    InstanceClass result;
    if (m->size > k) result = INSTANCE_NO;
    else if (m->size == 0) result = INSTANCE_YES;
    else result = INSTANCE_UNKNOWN;
    match_free(m);
    return result;
}

/* ---- L2: Kernelization Pipeline ---- */
typedef struct {
    ParamInstance*  input;
    KernelGraph*    kernel;
    int             kernel_k;
    KernelResult*   result;
    ReductionTrace* trace;
    bool            success;
} KernelPipeline;

KernelPipeline* kp_create(void) {
    return calloc(1, sizeof(KernelPipeline));
}

void kp_free(KernelPipeline* kp) {
    if (!kp) return;
    pi_free(kp->input);
    kg_free(kp->kernel);
    kr_free(kp->result);
    rt_free(kp->trace);
    free(kp);
}

bool kp_run_vertex_cover(KernelPipeline* kp, KernelGraph* g, int k,
                         const char* method) {
    if (!kp || !g) return false;
    kp->input = pi_create("VERTEX-COVER", g->n, k);
    kp->trace = rt_create();
    InstanceClass ic = kernel_classify_instance(g, k);
    if (ic == INSTANCE_YES) {
        kp->kernel = kg_create(0);
        kp->kernel_k = 0; kp->success = true;
        return true;
    }
    if (ic == INSTANCE_NO) {
        kp->success = false; return false;
    }

    int wk = k;
    KernelGraph* ker = NULL;
    clock_t start = clock();
    bool ok = false;

    if (!method || !strcmp(method, "buss"))
        ok = kernel_buss_vertex_cover(g, k, &ker, &wk);
    else if (!strcmp(method, "nt"))
        ok = kernel_nemhauser_trotter(g, k, &ker, &wk);
    else if (!strcmp(method, "crown"))
        ok = kernel_crown_exhaustive(g, &wk, &ker);
    else
        ok = kernel_reduce_with_trace(g, &wk, &ker, kp->trace);
    clock_t end = clock();

    if (!ok) { kp->success = false; return false; }
    kp->kernel = ker; kp->kernel_k = wk; kp->success = true;

    kp->result = kr_create(g->n, g->m, k);
    kp->result->kernel_n = kg_count_active_vertices(ker);
    kp->result->kernel_m = kg_count_edges(ker);
    kp->result->kernel_k = wk;
    kp->result->reduction_ratio = kernel_reduction_ratio(g->n,
        kp->result->kernel_n);
    kp->result->is_polynomial = true;
    kp->result->poly_exponent = (method && !strcmp(method, "nt")) ? 1 : 2;
    kp->result->time_seconds = (double)(end - start) / CLOCKS_PER_SEC;
    return true;
}

void kp_print_summary(const KernelPipeline* kp) {
    if (!kp) { printf("KernelPipeline(NULL)\n"); return; }
    printf("=== Kernelization Pipeline ===\n");
    if (kp->input) pi_print(kp->input);
    printf("Success: %s\n", kp->success ? "YES" : "NO");
    if (kp->success) {
        printf("Kernel: |V|=%d, |E|=%d, k=%d\n",
               kp->kernel ? kg_count_active_vertices(kp->kernel) : 0,
               kp->kernel ? kg_count_edges(kp->kernel) : 0, kp->kernel_k);
        if (kp->result) kr_print(kp->result);
    }
    if (kp->trace && kp->trace->count > 0) rt_print(kp->trace);
    printf("==============================\n");
}
