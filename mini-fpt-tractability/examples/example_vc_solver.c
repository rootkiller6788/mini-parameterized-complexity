#include "../include/fpt_tractability.h"
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    printf("=== Vertex Cover FPT Solver Demo ===\n\n");
    ParamGraph* g = pg_create(6);
    pg_add_edge(g,0,1); pg_add_edge(g,0,2); pg_add_edge(g,1,3);
    pg_add_edge(g,2,3); pg_add_edge(g,3,4); pg_add_edge(g,4,5);
    pg_compute_degrees(g);
    printf("Graph: n=%d, m=%d\n", g->n, g->m);
    pg_print(g);
    for (int k = 0; k <= 4; k++) {
        VertexCoverSolution* vc = NULL;
        if (vc_bounded_search_tree(g, k, &vc)) {
            printf("\nk=%d: FOUND VC of size %d: ", k, vc->size);
            for (int i = 0; i < vc->size; i++) printf("%d ", vc->vertices[i]);
            printf("(valid=%s)\n", vc_is_valid(g, vc) ? "yes" : "no");
            vc_free(vc);
        } else {
            printf("\nk=%d: NO solution\n", k);
        }
    }
    pg_free(g);
    return 0;
}