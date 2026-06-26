#include "kernelization.h"
#include "kernel_graph.h"
#include "crown_reduction.h"
#include <stdio.h>

int main(void) {
    printf("=== Nemhauser-Trotter and Crown Kernelization ===\n\n");

    printf("Creating graph: path P6 with chord\n");
    KernelGraph* g = kg_create(6);
    /* Path 0-1-2-3-4-5 + chord 1-3 */
    kg_add_edge(g, 0, 1); kg_add_edge(g, 1, 2);
    kg_add_edge(g, 2, 3); kg_add_edge(g, 3, 4);
    kg_add_edge(g, 4, 5); kg_add_edge(g, 1, 3);
    kg_compute_degrees(g);

    printf("Original: n=%d m=%d\n", g->n, g->m);
    printf("Degrees: ");
    for (int i = 0; i < g->n; i++) printf("%d ", g->degrees[i]);
    printf("\n\n");

    printf("--- Method 1: Nemhauser-Trotter LP Kernel ---\n");
    int k = 3;
    KernelGraph* nt_kernel = NULL;
    int nt_k = 0;
    bool nt_ok = kernel_nemhauser_trotter(g, k, &nt_kernel, &nt_k);
    if (nt_ok) {
        printf("NT Kernel: n=%d m=%d k=%d\n",
               kg_count_active_vertices(nt_kernel),
               kg_count_edges(nt_kernel), nt_k);
        printf("NT bound: kernel should have <= 2k = %d vertices\n", 2 * nt_k);
    }

    printf("\n--- Method 2: Crown Reduction ---\n");
    int ck = 3;
    KernelGraph* crown_kernel = NULL;
    bool crown_ok = kernel_crown_exhaustive(g, &ck, &crown_kernel);
    if (crown_ok) {
        printf("Crown Kernel: n=%d m=%d k=%d\n",
               kg_count_active_vertices(crown_kernel),
               kg_count_edges(crown_kernel), ck);
        printf("Crown bound: kernel should have <= 3k = %d vertices\n", 3 * ck);
    }

    printf("\nComparison:\n");
    printf("  NT kernel: 2k vertices bound (optimal for Vertex Cover)\n");
    printf("  Crown kernel: 3k vertices bound (simpler to compute)\n");
    printf("  Both are polynomial kernels.\n");

    kg_free(g);
    if (nt_kernel) kg_free(nt_kernel);
    if (crown_kernel) kg_free(crown_kernel);
    return 0;
}
