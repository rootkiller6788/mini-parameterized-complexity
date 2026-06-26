#include "w_hierarchy.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("=== k-DOMINATING-SET Example (W[2]-complete) ===\n\n");
    int n = 6, k = 2;
    KDominatingSetInstance* ds = kds_create(n, k);

    /* Star-like graph: vertices 0,1 connected to many others */
    kds_set_edge(ds, 0, 1, true);
    kds_set_edge(ds, 0, 2, true);
    kds_set_edge(ds, 0, 3, true);
    kds_set_edge(ds, 1, 4, true);
    kds_set_edge(ds, 1, 5, true);

    printf("Graph: n=%d, parameter k=%d\n", n, k);
    printf("Edges: (0,1) (0,2) (0,3) (1,4) (1,5)\n\n");

    /* Check if dominating set of size k exists */
    bool has_ds = kds_decision(ds);
    printf("Has dominating set of size <= %d: %s\n", k, has_ds ? "YES" : "NO");

    int* dset = kds_find_one(ds);
    if (dset) {
        printf("Found dominating set: {");
        for (int i = 0; dset[i] >= 0; i++)
            printf("%d%s", dset[i], dset[i+1] >= 0 ? "," : "");
        printf("}\n");
        free(dset);
    }

    printf("Minimum dominating set size: %d\n", kds_min_k(ds));

    /* Convert to Set Cover */
    KSetCoverInstance* sc = kds_to_ksc(ds);
    if (sc) {
        printf("\nReduced to SET-COVER: universe=%d, sets=%d, k=%d\n",
               sc->universe_size, sc->num_sets, sc->k);
        bool has_sc = ksc_decision_bruteforce(sc);
        printf("Set cover exists: %s\n", has_sc ? "YES" : "NO");

        double ratio;
        bool greedy_ok = ksc_greedy_approx(sc, NULL, NULL, &ratio);
        printf("Greedy approx ratio: %.2f\n", ratio);
        ksc_free(sc);
    }

    WClassification wc;
    w_get_classification("k-DOMINATING-SET", &wc);
    printf("\nClassification:\n");
    w_print_classification(&wc);
    free(wc.name);

    printf("\nk-DOMINATING-SET is W[2]-complete.\n");
    printf("Contrast: k-VERTEX-COVER is FPT but k-DOMINATING-SET is W[2]-complete.\n");

    kds_free(ds);
    return 0;
}
