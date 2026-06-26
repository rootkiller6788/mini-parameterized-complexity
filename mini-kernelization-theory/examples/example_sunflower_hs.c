#include "kernelization.h"
#include "kernel_graph.h"
#include "sunflower_kernel.h"
#include "kernel_size_bounds.h"
#include <stdio.h>

int main(void) {
    printf("=== Sunflower Lemma Kernelization for d-Hitting Set ===\n\n");

    printf("The Sunflower Lemma (Erdos-Rado 1960):\n");
    printf("  If a family of d-sets has > s!(d-1)^s sets,\n");
    printf("  it contains a sunflower with s+1 petals.\n\n");

    printf("Application to kernelization:\n");
    printf("  For d-Hitting Set parameterized by k,\n");
    printf("  a sunflower with k+2 petals allows safe reduction.\n");
    printf("  Result: kernel with O(k^d) sets (polynomial for fixed d).\n\n");

    printf("--- Example 1: 3-Hitting Set with Sunflower ---\n");
    Hypergraph* hg1 = hg_create_example_3hs(1);
    hg_print(hg1);

    printf("\nDetecting sunflower with k=1 (need 3 petals)...\n");
    Sunflower* sf = sunflower_find_greedy(hg1, 1);
    if (sf && sf->found) {
        printf("Sunflower FOUND! Core size=%d, petals=%d\n",
               sf->core_size, sf->num_petals);
        printf("Core: {");
        for (int i = 0; i < sf->core_size; i++)
            printf("%d%s", sf->core[i], i+1 < sf->core_size ? "," : "");
        printf("}\n\n");
        for (int i = 0; i < sf->num_petals; i++) free(sf->petals[i]);
        free(sf->petals); free(sf->core); free(sf);
    }

    printf("Applying sunflower kernelization...\n");
    Hypergraph* kernel_hg = NULL;
    bool ok = sunflower_kernelize(hg1, 1, &kernel_hg);
    if (ok) {
        printf("Kernel hypergraph:\n");
        hg_print(kernel_hg);
        long long bound = sunflower_size_bound(1, 3);
        printf("Size bound for k=1,d=3: %lld sets\n", bound);
        printf("Actual kernel size: %d sets\n", kernel_hg->num_edges);
        hg_free(kernel_hg);
    }

    printf("\n--- Example 2: Kernels without Sunflower ---\n");
    Hypergraph* hg2 = hg_create_example_3hs(3);
    hg_print(hg2);
    printf("Note: This instance may not have a large sunflower.\n");
    printf("Sunflower kernelization is still valid (just no reduction).\n\n");

    /* Print known bounds */
    printf("--- Known Kernelization Lower Bounds ---\n");
    kernel_lb_print_known_results();

    hg_free(hg1);
    hg_free(hg2);
    return 0;
}
