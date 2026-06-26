#include "w_hierarchy.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("=== k-CLIQUE Example (W[1]-complete) ===\n\n");
    int n = 6, k = 3;
    KCliqueInstance* ci = kclique_create(n, k);

    /* Create a graph with a triangle (0-1-2) and extra edges */
    kclique_set_edge(ci, 0, 1, true);
    kclique_set_edge(ci, 1, 2, true);
    kclique_set_edge(ci, 0, 2, true);
    kclique_set_edge(ci, 2, 3, true);
    kclique_set_edge(ci, 3, 4, true);
    kclique_set_edge(ci, 4, 5, true);
    kclique_set_edge(ci, 3, 5, true);

    printf("Graph: n=%d vertices, parameter k=%d\n", n, k);
    printf("Edges: (0,1) (0,2) (1,2) (2,3) (3,4) (3,5) (4,5)\n\n");

    bool has_k3 = kclique_decision(ci);
    printf("Has 3-clique: %s\n", has_k3 ? "YES" : "NO");

    int* clique = kclique_find_one(ci);
    if (clique) {
        printf("Found clique: {");
        for (int i = 0; i < k; i++) printf("%d%s", clique[i], i < k-1 ? "," : "");
        printf("}\n");
        free(clique);
    }

    printf("Total 3-cliques: %d\n", kclique_count(ci));
    printf("Min clique size: %d\n", kclique_min_k(ci));
    printf("Max clique size: %d\n", kclique_max_size(ci));

    WClassification wc;
    w_get_classification("k-CLIQUE", &wc);
    printf("\nClassification:\n");
    w_print_classification(&wc);
    free(wc.name);

    printf("\nk-CLIQUE is W[1]-complete (Downey & Fellows 1995).\n");
    printf("Under ETH, requires n^{Omega(k)} time.\n");

    kclique_free(ci);
    return 0;
}
