#include "../include/fpt_tractability.h"
#include <stdio.h>
#include <time.h>
int main(void) {
    printf("=== VC Scaling Benchmark ===\n");
    for (int n = 10; n <= 100; n += 30) {
        ParamGraph* g = pg_create_random(n, 0.15);
        clock_t start = clock();
        VertexCoverSolution* vc = NULL;
        vc_bounded_search_tree(g, 5, &vc);
        clock_t end = clock();
        double ms = 1000.0 * (end - start) / CLOCKS_PER_SEC;
        printf("n=%3d: %.2fms (VC found: %s)\n", n, ms, vc ? "yes" : "no");
        if (vc) vc_free(vc);
        pg_free(g);
    }
    return 0;
}