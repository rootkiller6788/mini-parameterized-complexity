#include "../include/fpt_tractability.h"
#include <stdio.h>
int main(void) {
    printf("=== Kernelization Demo ===\n\n");
    ParamGraph* g = pg_create_random(20, 0.3);
    printf("Original graph: n=%d, m=%d\n", g->n, g->m);
    for (int k = 1; k <= 10; k++) {
        ParamGraph* kernel = NULL;
        VertexCoverSolution* vc = NULL;
        if (vc_buss_kernel(g, k, &kernel, &vc)) {
            printf("k=%d: kernel size=%d (ratio=%.1f%%)", k, kernel ? kernel->n : 0,
                   100.0 * (kernel ? kernel->n : 0) / g->n);
            if (vc) printf(", cover_size=%d", vc->size);
            printf("\n");
            if (kernel) pg_free(kernel);
            if (vc) vc_free(vc);
        }
    }
    pg_free(g);
    return 0;
}