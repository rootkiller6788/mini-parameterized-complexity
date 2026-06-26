#include "kernelization.h"
#include "kernel_graph.h"
#include <stdio.h>

int main(void) {
    printf("=== Buss Kernelization for Vertex Cover ===\n\n");
    printf("Creating graph with n=8 vertices...\n");
    KernelGraph* g = kg_create(8);

    /* Edges: two disjoint stars */
    kg_add_edge(g, 0, 1); kg_add_edge(g, 0, 2); kg_add_edge(g, 0, 3);
    kg_add_edge(g, 4, 5); kg_add_edge(g, 4, 6); kg_add_edge(g, 4, 7);
    kg_compute_degrees(g);

    printf("Original: n=%d m=%d\n", g->n, g->m);
    printf("Degrees: ");
    for (int i = 0; i < g->n; i++) printf("%d ", g->degrees[i]);
    printf("\n\n");

    printf("Vertex Cover parameter k=4:\n");
    printf("  deg(0)=3 <= 4, deg(4)=3 <= 4\n");
    printf("  High-degree rule does NOT apply.\n");
    printf("  Leaf rule applies to leaves 1,2,3,5,6,7\n\n");

    int k = 4;
    KernelGraph* kernel = NULL;
    int kernel_k = 0;

    bool ok = kernel_buss_vertex_cover(g, k, &kernel, &kernel_k);
    printf("Kernelization result: %s\n", ok ? "YES instance" : "NO instance");
    if (ok) {
        printf("  Kernel: n=%d m=%d k=%d\n",
               kg_count_active_vertices(kernel), kg_count_edges(kernel), kernel_k);
        printf("  Reduction: %.1fx\n",
               (double)g->n / (double)(kg_count_active_vertices(kernel) + 1));
    }

    printf("\nExplanation: Leaves 1,2,3 force vertex 0 into cover.\n");
    printf("Leaves 5,6,7 force vertex 4 into cover. k'=4-2=2.\n");
    printf("Kernel: only vertices 0 and 4 remain, no edges between them.\n");

    kg_free(g);
    if (kernel) kg_free(kernel);
    return ok ? 0 : 1;
}
