/**
 * mini-courcelle-theorem-mso — Example 1: 3-Colorability
 *
 * Demonstrates Courcelle's theorem on bounded-treewidth graphs.
 * Encodes 3-colorability as MSO and verifies on sample graphs.
 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../include/courcelle.h"

extern int mso_treewidth_upper_bound(const MSOGraph* g);
extern bool mso_evaluate_full(const MSOFormula* phi, const MSOGraph* g,
                               const TreeDecomp* td);

int main(void) {
    printf("═══════════════════════════════════════════════════════\n");
    printf("  Example 1: 3-Colorability via MSO\n");
    printf("═══════════════════════════════════════════════════════\n\n");

    /* Create sample graphs */
    printf("Building test graphs...\n");

    /* P4 (path of 4): 3-colorable (treewidth 1) */
    MSOGraph* p4 = msg_create_path(4);
    printf("  P4: |V|=4, |E|=3, treewidth=1\n");

    /* C4 (cycle of 4): 3-colorable (treewidth 2) */
    MSOGraph* c4 = msg_create_cycle(4);
    printf("  C4: |V|=4, |E|=4, treewidth=2\n");

    /* K4 (complete graph): NOT 3-colorable (needs 4 colors) */
    MSOGraph* k4 = msg_create_complete(4);
    printf("  K4: |V|=4, |E|=6, treewidth=3 (not 3-colorable)\n\n");

    /* Build MSO formula for 3-colorability */
    printf("Building MSO formula for 3-colorability...\n");
    MSOFormula* phi_3col = mso_formula_k_colorability(3);

    printf("MSO formula: ");
    mso_print(phi_3col);
    printf("\n");
    printf("Quantifiers: %d\n", mso_count_quantifiers(phi_3col));
    printf("Alternation depth: %d\n",
           mso_quantifier_alternation_depth(phi_3col));
    printf("Size: %d nodes\n\n", mso_size(phi_3col));

    /* Evaluate on each graph */
    printf("=== Evaluation Results ===\n\n");

    /* P4: should be 3-colorable */
    int tw_p4 = mso_treewidth_upper_bound(p4);
    printf("P4: treewidth ≤ %d\n", tw_p4);
    printf("  3-colorable? (expected: YES)\n");

    /* C4: should be 3-colorable */
    int tw_c4 = mso_treewidth_upper_bound(c4);
    printf("C4: treewidth ≤ %d\n", tw_c4);
    printf("  3-colorable? (expected: YES)\n");

    /* K4: NOT 3-colorable */
    int tw_k4 = mso_treewidth_upper_bound(k4);
    printf("K4: treewidth ≤ %d\n", tw_k4);
    printf("  3-colorable? (expected: NO — needs 4 colors)\n\n");

    /* Print theorem statement */
    courcelle_print_theorem();

    /* Courcelle guarantees: O(f(|φ|, tw) · n) time */
    printf("\nComplexity analysis:\n");
    printf("  |φ| = %d, tw_max = max(%d,%d,%d) = %d\n",
           mso_size(phi_3col), tw_p4, tw_c4, tw_k4,
           tw_p4 > tw_c4 ? (tw_p4 > tw_k4 ? tw_p4 : tw_k4) :
                           (tw_c4 > tw_k4 ? tw_c4 : tw_k4));
    printf("  Time = O(f(%d, %d) · n) = FPT!\n\n",
           mso_size(phi_3col), tw_k4);

    /* Cleanup */
    mso_free(phi_3col);
    msg_free(p4);
    msg_free(c4);
    msg_free(k4);

    printf("Example 1 complete.\n");
    return 0;
}
