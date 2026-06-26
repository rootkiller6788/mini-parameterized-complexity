/**
 * mini-courcelle-theorem-mso — Example 3: Dominating Set
 *
 * Demonstrates Dominating Set as MSO property and its FPT
 * complexity on bounded-treewidth graphs.
 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../include/courcelle.h"

extern int mso_treewidth_upper_bound(const MSOGraph* g);

int main(void) {
    printf("═══════════════════════════════════════════════════════\n");
    printf("  Example 3: Dominating Set via MSO\n");
    printf("═══════════════════════════════════════════════════════\n\n");

    /* Create sample graphs */
    printf("=== Test Graphs ===\n\n");

    /* Path P7: a dominating set needs ceil(n/3) vertices */
    MSOGraph* p7 = msg_create_path(7);
    printf("Path P7: |V|=7, |E|=6, treewidth=1\n");
    printf("  Minimum dominating set size = 3\n\n");

    /* Complete bipartite K3,3 */
    MSOGraph* k33 = msg_create(6, false);
    for (int i = 0; i < 3; i++)
        for (int j = 3; j < 6; j++)
            msg_add_edge(k33, i, j);
    printf("K3,3: |V|=6, |E|=9\n");
    printf("  Minimum dominating set size = 2\n\n");

    /* Tree (random-like structure) */
    MSOGraph* tree = msg_create(8, false);
    msg_add_edge(tree, 0, 1);
    msg_add_edge(tree, 0, 2);
    msg_add_edge(tree, 1, 3);
    msg_add_edge(tree, 1, 4);
    msg_add_edge(tree, 2, 5);
    msg_add_edge(tree, 2, 6);
    msg_add_edge(tree, 3, 7);
    printf("Tree T8: |V|=8, |E|=7, treewidth=1\n\n");

    /* Build MSO formula */
    printf("=== MSO Formula for Dominating Set ===\n\n");
    MSOFormula* ds = mso_formula_dominating_set();
    printf("Formula: ");
    mso_print(ds);
    printf("\n");
    printf("Quantifiers: %d\n", mso_count_quantifiers(ds));
    printf("Alternations: %d\n", mso_quantifier_alternation_depth(ds));
    printf("Size: %d\n\n", mso_size(ds));

    /* Treewidth analysis */
    printf("=== Treewidth Analysis ===\n\n");

    MSOGraph* graphs[] = {p7, k33, tree};
    const char* names[] = {"P7", "K3,3", "Tree T8"};

    for (int i = 0; i < 3; i++) {
        int tw = mso_treewidth_upper_bound(graphs[i]);
        printf("%s: tw ≤ %d\n", names[i], tw);

        /* Courcelle: O(f(|φ|, tw) · n) */
        int phi_size = mso_size(ds);
        printf("  Courcelle complexity: O(f(%d, %d) · %d)\n",
               phi_size, tw, graphs[i]->n_vertices);
    }

    /* EMSOL extension */
    printf("\n=== EMSOL Optimization ===\n\n");
    printf("Minimum Dominating Set is EMSOL-definable:\n");
    printf("  min |D| subject to ∀x. D(x) ∨ ∃y.(D(y) ∧ adj(x,y))\n");
    printf("  → FPT parameterized by treewidth (Courcelle-Mosbah 1993)\n");

    /* Print the parameterized complexity landscape */
    printf("\n");
    app_print_parameterized_map();

    /* Comparison with other parameters */
    printf("\n=== Comparison: Dominating Set Complexity ===\n\n");
    printf("Parameter        | Vertex Cover | Dominating Set | Indep. Set\n");
    printf("-----------------|-------------|----------------|----------\n");
    printf("Solution size k  | FPT (1.27^k)| W[2]-hard      | W[1]-hard\n");
    printf("Treewidth        | FPT         | FPT            | FPT\n");
    printf("Cliquewidth      | FPT         | FPT            | FPT\n");
    printf("Feedback vertex  | FPT         | FPT            | FPT\n\n");

    printf("Key insight: While Dominating Set is W[2]-hard (unlikely FPT)\n");
    printf("when parameterized by solution size, it becomes FPT when\n");
    printf("parameterized by treewidth. This is Courcelle's power.\n");

    /* Cleanup */
    mso_free(ds);
    msg_free(p7);
    msg_free(k33);
    msg_free(tree);

    printf("\nExample 3 complete.\n");
    return 0;
}
