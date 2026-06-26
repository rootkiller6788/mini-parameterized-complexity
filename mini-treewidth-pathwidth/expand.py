import os
BASE = r"F:\nano-everything\mini-theory-of-computation\7. mini-parameterized-complexity\mini-treewidth-pathwidth"

# Expand tw_kernel.c
extra = r"""
/* L8: Kernelization Lower Bounds
 * Bodlaender et al. (2009): some FPT problems have no polynomial
 * kernel unless NP subseteq coNP/poly. Uses OR/AND-composition. */

int tw_kernel_treewidth_vertex_cover(const TWGraph* g, int k) {
    int tw_ub = tw_ub_min_degree(g);
    if (tw_ub <= 5 && g->n <= 50) {
        TreeDecomposition* td = tw_compute_decomposition(g, tw_ub);
        if (td) { int vc = tw_dp_vertex_cover(g, td); td_free(td); if (vc >= 0 && vc <= k) return vc; }
    }
    return tw_kernel_buss_vertex_cover(g, k);
}

void tw_kernel_print_theory(void) {
    printf("=== Kernelization Theory ===\n");
    printf("Def: poly-time (x,k) -> (x',k') with |x'|<=g(k), equivalence preserved\n");
    printf("Theorem: P is FPT iff P has kernelization (Downey-Fellows)\n");
    printf("Vertex Cover: O(k^2) kernel (Buss), O(k) via crown reduction\n");
    printf("Nemhauser-Trotter: LP half-integral kernel size <= 2k\n");
    printf("Lower bounds: some FPT problems have no poly kernel (Bodlaender+ 2009)\n");
    printf("Treewidth kernel: O(k*tw) for VC parameterized by tw\n");
}

double tw_kernel_vc_lp_relaxation(const TWGraph* g) {
    if (!g || g->m == 0) return 0.0;
    int n = g->n;
    bool* matched = calloc(n, sizeof(bool));
    int match_sz = 0;
    for (int u = 0; u < n; u++) {
        if (matched[u]) continue;
        for (int j = 0; j < g->adj_list_sizes[u]; j++) {
            int v = g->adj_lists[u][j];
            if (!matched[v]) { matched[u] = matched[v] = true; match_sz++; break; }
        }
    }
    free(matched);
    return (double)match_sz;
}
"""
with open(os.path.join(BASE, "src/tw_kernel.c"), "a") as f:
    f.write(extra)
print("tw_kernel.c expanded:", extra.count("\n"), "new lines")
