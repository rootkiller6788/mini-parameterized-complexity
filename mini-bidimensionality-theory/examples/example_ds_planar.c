#include <stdio.h>
#include <stdlib.h>
#include "bidimensionality.h"
#include "tree_decomposition.h"
#include "baker_technique.h"

int main(void) {
    printf("=== Example: Planar Dominating Set (Baker EPTAS) ===\n\n");

    int n = 10;
    Graph* g = graph_create(n, 0);

    /* Build a 2x5 grid-like planar graph */
    graph_add_edge(g, 0, 1); graph_add_edge(g, 0, 5);
    graph_add_edge(g, 1, 2); graph_add_edge(g, 1, 6);
    graph_add_edge(g, 2, 3); graph_add_edge(g, 2, 7);
    graph_add_edge(g, 3, 4); graph_add_edge(g, 3, 8);
    graph_add_edge(g, 4, 9);
    graph_add_edge(g, 5, 6); graph_add_edge(g, 6, 7);
    graph_add_edge(g, 7, 8); graph_add_edge(g, 8, 9);

    printf("Planar grid-like graph: n=%d, m=%d\n", g->n, g->m);

    /* BFS layering */
    BFSLayers* bl = baker_bfs_layers(g, 0);
    if (bl) {
        printf("BFS layers: %d layers, max depth=%d\n", bl->n_layers, bl->max_layer);
        for (int l = 0; l < bl->n_layers && l < 5; l++)
            printf("  Layer %d: %d vertices\n", l, bl->layer_size[l]);
        baker_bfs_free(bl);
    }

    /* Baker EPTAS for Dominating Set at different epsilons */
    double epsilons[] = {1.0, 0.5, 0.25};
    for (int i = 0; i < 3; i++) {
        double eps = epsilons[i];
        printf("\n--- eps=%.2f, ell=%d ---\n", eps, (int)ceil(1.0/eps));
        int ds = baker_eptas_dominating_set(g, eps, NULL);
        printf("  Dominating Set size (approx): %d\n", ds);
        printf("  Guarantee: (1+%.2f)-approximation\n", eps);
        printf("  Time bound: O(2^{%.1f} * n^2)\n", 3.0 * ceil(1.0/eps));
    }

    /* Bidimensionality: DS is contraction-bidimensional */
    printf("\nDominating Set classification:\n");
    printf("  minor-bidimensional: %s\n",
           bidim_is_minor_bidimensional(BIDIM_DOM_SET) ? "yes" : "no");
    printf("  contraction-bidimensional: %s\n",
           bidim_is_contraction_bidimensional(BIDIM_DOM_SET) ? "yes" : "no");
    printf("  Subexponential FPT on planar graphs: O(2^{O(sqrt(k))} * n)\n");

    /* Treewidth of the graph */
    int tw = td_upper_bound_elimination(g);
    printf("  Treewidth (upper bound): %d\n", tw);

    graph_free(g);
    printf("\n=== Done ===\n");
    return 0;
}
