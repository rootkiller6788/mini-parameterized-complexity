#include <stdio.h>
#include <stdlib.h>
#include "bidimensionality.h"
#include "tree_decomposition.h"
#include "planar_fpt.h"

int main(void) {
    printf("=== Example: Planar Vertex Cover (Bidimensional FPT) ===\n\n");

    int n = 8;
    Graph* g = graph_create(n, 0);

    /* Build a planar graph: outer cycle + chord */
    graph_add_edge(g, 0, 1); graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 3); graph_add_edge(g, 3, 4);
    graph_add_edge(g, 4, 5); graph_add_edge(g, 5, 6);
    graph_add_edge(g, 6, 7); graph_add_edge(g, 7, 0);
    graph_add_edge(g, 0, 3); graph_add_edge(g, 4, 7);

    printf("Graph: n=%d, m=%d, genus=%d\n", g->n, g->m, g->genus);

    /* Compute treewidth upper bound */
    int tw = td_upper_bound_elimination(g);
    printf("Treewidth upper bound: %d\n", tw);

    /* Grid minor lower bound */
    int grid_lb = td_lower_bound_grid_minor(g);
    printf("Grid minor lower bound: %d\n", grid_lb);

    /* Bidimensional win-win for Vertex Cover with k=4 */
    int k = 4;
    printf("\nSolving Vertex Cover with k=%d:\n", k);

    int thresh = bidim_treewidth_threshold(k, BIDIM_VERTEX_COVER);
    printf("  Treewidth threshold: %d\n", thresh);

    if (tw >= thresh) {
        printf("  tw=%d >= threshold=%d -> using shortcut (NO if grid VC > k)\n", tw, thresh);
    } else {
        printf("  tw=%d < threshold=%d -> using DP on tree decomposition\n", tw, thresh);
    }

    /* Run subexponential FPT solver */
    PlanarFPTResult* res = pfpt_vertex_cover(g, k);
    if (res) {
        printf("  Optimal VC size: %d\n", res->optimal_value);
        printf("  Used shortcut: %s\n", res->used_shortcut ? "yes" : "no");
        printf("  Theoretical time: O(2^{%.2f sqrt(k)} * n)\n",
               pfpt_subexponential_constant(BIDIM_VERTEX_COVER));
        if (res->optimal_value <= k)
            printf("  Result: YES (VC of size <= %d exists)\n", k);
        else
            printf("  Result: NO (need at least %d vertices)\n", res->optimal_value);
        pfpt_free_result(res);
    }

    /* Show grid parameter lower bounds */
    printf("\nGrid minor lower bounds (for 4x4 grid):\n");
    printf("  VC(4x4) = %d\n", gm_vertex_cover_number(gm_create(4,4)));
    printf("  DS(4x4) = %d\n", gm_dominating_set_number(gm_create(4,4)));
    printf("  FVS(4x4) = %d\n", gm_fvs_number(gm_create(4,4)));

    graph_free(g);
    printf("\n=== Done ===\n");
    return 0;
}
