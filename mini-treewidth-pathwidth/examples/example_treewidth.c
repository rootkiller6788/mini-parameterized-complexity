#include "treewidth.h"
#include "tw_graph_utils.h"
#include "tw_dp.h"
#include <stdio.h>

int main(void) {
    printf("=== Treewidth Example: Grid Graph ===\n\n");
    int rows = 3, cols = 4;
    TWGraph* g = twg_create_grid(rows, cols);
    printf("Created %dx%d grid graph: |V|=%d, |E|=%d\n", rows, cols, g->n, g->m);
    printf("  Theoretical treewidth: %d\n", tw_of_grid(rows, cols));
    printf("  Upper bound (min-degree): %d\n", tw_ub_min_degree(g));
    printf("  Upper bound (min-fill): %d\n", tw_ub_min_fill(g));
    printf("  Lower bound (min-degree): %d\n", tw_lb_min_degree(g));
    printf("  Lower bound (max-clique): %d\n", tw_lb_max_clique(g));
    if (g->n <= 12) {
        printf("  Exact treewidth: %d\n", tw_exact_bruteforce(g));
    }
    twg_free(g);

    printf("\n=== Path Example ===\n\n");
    g = twg_create_path(8);
    printf("Path P_8: |V|=%d, |E|=%d\n", g->n, g->m);
    printf("  Theoretical treewidth: %d\n", tw_of_path(8));
    printf("  Exact treewidth: %d\n", tw_exact_bruteforce(g));
    twg_free(g);

    printf("\n=== Complete Graph K_5 ===\n\n");
    g = twg_create_complete(5);
    printf("K_5: |V|=%d, |E|=%d\n", g->n, g->m);
    printf("  Theoretical treewidth: %d\n", tw_of_complete(5));
    printf("  Exact treewidth: %d\n", tw_exact_bruteforce(g));
    twg_free(g);

    tw_print_info();
    return 0;
}
