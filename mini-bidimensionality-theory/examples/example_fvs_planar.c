#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bidimensionality.h"
#include "tree_decomposition.h"
#include "parameterized_kernel.h"
#include "grid_minors.h"
#include "planar_fpt.h"

int main(void) {
    printf("=== Example: Feedback Vertex Set & Kernelization ===\n\n");

    int n = 9;
    Graph* g = graph_create(n, 0);

    /* Build a planar graph with several triangles (cycles of length 3) */
    /* Triangle 1: 0-1-2 */
    graph_add_edge(g, 0, 1); graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    /* Triangle 2: 3-4-5 sharing vertex 2 */
    graph_add_edge(g, 2, 3); graph_add_edge(g, 3, 4);
    graph_add_edge(g, 4, 2);
    /* Triangle 3: 5-6-7 */
    graph_add_edge(g, 5, 6); graph_add_edge(g, 6, 7);
    graph_add_edge(g, 7, 5);
    /* Connect triangles with edges */
    graph_add_edge(g, 0, 8); graph_add_edge(g, 8, 5);

    printf("Planar graph with cycles: n=%d, m=%d\n", g->n, g->m);
    printf("Planarity check: %s\n", graph_is_planar_check(g) ? "planar" : "nonplanar");

    /* FVS via DFS-based cycle breaking */
    TreeDecomposition* td = td_create_from_elimination(g, 10);
    if (td) {
        int* fvs_sol = NULL;
        int fvs_size = td_dp_fvs(td, &fvs_sol);
        printf("FVS solution size (cycle-breaking): %d\n", fvs_size);
        if (fvs_sol) {
            printf("  Vertices in FVS: ");
            for (int v = 0; v < g->n; v++)
                if (fvs_sol[v]) printf("%d ", v);
            printf("\n");
            free(fvs_sol);
        }
        td_free(td);
    }

    /* Bidimensionality classification */
    printf("\nFVS classification:\n");
    printf("  minor-bidimensional: %s\n",
           bidim_is_minor_bidimensional(BIDIM_FVS) ? "yes" : "no");
    printf("  contraction-bidimensional: %s\n",
           bidim_is_contraction_bidimensional(BIDIM_FVS) ? "yes" : "no");
    printf("  Grid FVS(4x4) lower bound: %d\n", gmt_grid_fvs(4));

    /* Kernelization: linear kernel for Vertex Cover */
    Graph* g2 = graph_create(8, 0);
    graph_add_edge(g2, 0, 1); graph_add_edge(g2, 0, 2);
    graph_add_edge(g2, 1, 3); graph_add_edge(g2, 2, 3);
    graph_add_edge(g2, 3, 4); graph_add_edge(g2, 4, 5);
    graph_add_edge(g2, 5, 6); graph_add_edge(g2, 6, 7);

    printf("\nVertex Cover kernelization:\n");
    printf("  Original: n=%d, k=%d\n", g2->n, 4);
    KernelResult* kr = pk_vertex_cover_kernel(g2, 4);
    if (kr) {
        printf("  Kernel size: %d (bound: 2k = %d)\n",
               kr->kernel_n, pk_vc_kernel_size_planar(4));
        printf("  Kernelizable: %s\n", kr->kernelizable ? "yes" : "no");
        printf("  Kernel k: %d\n", kr->kernel_k);
        pk_free_kernel(kr);
    }

    /* Subexponential FPT bound */
    int k = 4;
    printf("\nSubexponential FPT for FVS with k=%d:\n", k);
    printf("  Bound: O(2^{%.1f * sqrt(%d)} * n^{O(1)})\n",
           pfpt_subexponential_constant(BIDIM_FVS), k);
    int subexp = bidim_subexponential_bound(k);
    printf("  Numeric: 2^{sqrt(%d)} = %d\n", k, subexp);

    /* Win-win threshold */
    int th = gmt_fvs_win_win_threshold(k);
    printf("  Win-win treewidth threshold: %d\n", th);

    graph_free(g);
    graph_free(g2);
    printf("\n=== Done ===\n");
    return 0;
}
