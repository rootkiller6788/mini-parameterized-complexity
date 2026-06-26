#include "w_hierarchy.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("=== k-VERTEX-COVER Example (FPT) ===\n\n");
    int n = 8, k = 3;
    KVertexCoverInstance* vc = kvc_create(n, k);

    /* Create a graph: 0-1-2-3-4-5-6-7 (path + extra edges) */
    for (int i = 0; i < 7; i++) kvc_set_edge(vc, i, i+1, true);
    kvc_set_edge(vc, 0, 7, true); /* make it a cycle */
    kvc_set_edge(vc, 1, 3, true); /* chord */
    kvc_set_edge(vc, 2, 5, true); /* chord */

    printf("Graph: n=%d vertices, edges=%d, parameter k=%d\n",
           n, kvc_count_edges(vc), k);
    printf("Cycle (0..7) + chords (1,3) and (2,5)\n\n");

    /* Brute force decision */
    bool has_vc_bf = kvc_decision_bruteforce(vc);
    printf("Has vertex cover (brute force): %s\n", has_vc_bf ? "YES" : "NO");

    /* BST decision */
    bool has_vc_bst = kvc_decision_bst(vc);
    printf("Has vertex cover (BST O(2^k n)): %s\n", has_vc_bst ? "YES" : "NO");

    /* Find one */
    int sz;
    int* cover = kvc_find_one(vc, &sz);
    if (cover) {
        printf("Found cover of size %d: {", sz);
        for (int i = 0; cover[i] >= 0; i++)
            printf("%d%s", cover[i], cover[i+1] >= 0 ? "," : "");
        printf("}\n");
        free(cover);
    }

    /* Kernelization */
    ProblemKernel* pk_buss = kvc_buss_kernelization(vc);
    if (pk_buss) {
        printf("\nBuss kernelization:\n");
        pk_print(pk_buss);
        pk_free(pk_buss);
    }

    ProblemKernel* pk_nt = kvc_nt_kernel(vc);
    if (pk_nt) {
        printf("\nNemhauser-Trotter kernel (LP-based):\n");
        pk_print(pk_nt);
        pk_free(pk_nt);
    }

    int greedy_sz;
    kvc_decision_greedy_maxdegree(vc, &greedy_sz);
    printf("\nGreedy max-degree cover size: %d (<= k? %s)\n",
           greedy_sz, greedy_sz <= k ? "YES" : "NO");

    printf("\nKernel size bounds:\n");
    printf("  Buss: O(k^2) = O(%d)\n", kvc_kernel_size_bound(k, "Buss"));
    printf("  Crown: O(3k) = O(%d)\n", kvc_kernel_size_bound(k, "Crown"));
    printf("  NT: O(2k) = O(%d)\n", kvc_kernel_size_bound(k, "NT"));
    printf("  No O(k^{2-eps}) kernel unless NP subseteq coNP/poly.\n");

    WClassification wc;
    w_get_classification("k-VERTEX-COVER", &wc);
    printf("\nClassification:\n");
    w_print_classification(&wc);
    free(wc.name);

    kvc_free(vc);
    return 0;
}
