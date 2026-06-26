#include "../include/fpt_tractability.h"
#include "../include/fpt_algorithm.h"
#include <stdio.h>
int main(void) {
    printf("=== FPT Algorithm Flow Demo ===\n\n");
    ParamGraph* g = pg_create_cycle(8);
    printf("Graph: C8 (cycle on 8 vertices)\n");
    printf("VC size: "); fflush(stdout);
    for (int k = 1; k <= 4; k++) {
        VertexCoverSolution* vc = NULL;
        if (vc_bounded_search_tree(g, k, &vc)) { printf("%d\n", k); vc_free(vc); break; }
    }
    printf("Now running Buss kernelization...\n");
    ParamGraph* kernel = NULL;
    VertexCoverSolution* vc = NULL;
    if (vc_buss_kernel(g, 4, &kernel, &vc)) {
        printf("Kernel size: %d\n", kernel ? kernel->n : 0);
        if (vc) printf("Partial cover: %d vertices\n", vc->size);
        if (kernel) pg_free(kernel);
        if (vc) vc_free(vc);
    }
    pg_free(g);
    return 0;
}