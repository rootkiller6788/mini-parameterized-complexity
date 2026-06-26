/*============================================================================
 * example_clique_lower_bound.c
 *
 * L6: Demonstrates the OR-composition kernel lower bound for k-CLIQUE.
 *
 * k-CLIQUE asks: given graph G and integer k, does G contain a clique
 * of size >= k? This problem is W[1]-hard and has NO polynomial kernel
 * unless NP subseteq coNP/poly (Bodlaender et al. 2009).
 *
 * This example:
 * 1. Creates multiple k-CLIQUE instances
 * 2. Shows the OR-composition via disjoint union
 * 3. Verifies the parameter bound condition
 * 4. Demonstrates why this implies no polynomial kernel
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "or_composition.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>

int main(void) {
    printf("============================================================\n");
    printf("EXAMPLE: k-CLIQUE Kernel Lower Bound\n");
    printf("============================================================\n\n");

    /* Create 5 CLIQUE instances with various parameters */
    int num_instances = 5;
    KernelBound* instances[5];

    instances[0] = kb_create("k-CLIQUE", 200, 10);
    instances[1] = kb_create("k-CLIQUE", 300, 15);
    instances[2] = kb_create("k-CLIQUE", 250, 10);
    instances[3] = kb_create("k-CLIQUE", 400, 20);
    instances[4] = kb_create("k-CLIQUE", 150, 10);

    printf("Input Instances:\n");
    for (int i = 0; i < num_instances; i++) {
        printf("  Instance %d: n=%d, k=%d\n", i,
               instances[i]->n, instances[i]->k);
    }

    /* Check OR-composition compatibility */
    printf("\n--- OR-Composition Check ---\n");
    bool composable = kb_or_composition(
        (const KernelBound**)instances, num_instances);
    printf("OR-composable: %s\n", composable ? "YES" : "NO");

    /* Perform disjoint union composition */
    int composed_param = 0;
    bool du_ok = kb_compose_disjoint_union(
        (const KernelBound**)instances, num_instances, &composed_param);
    printf("Disjoint union construction: %s\n", du_ok ? "OK" : "FAILED");
    printf("Composed parameter k' = %d (max k_i = %d)\n",
           composed_param, 20);

    /* Verify the parameter bound */
    printf("\n--- Parameter Bound Verification ---\n");
    printf("Condition: k' <= poly(max_k + log t)\n");
    printf("  k' = %d\n", composed_param);
    printf("  max_k = %d\n", 20);
    printf("  log2(t) = log2(%d) = %.2f\n", num_instances,
           log2((double)num_instances));
    printf("  (max_k + log t + 1)^3 = %.2f\n",
           pow(20.0 + log2(5.0) + 1.0, 3.0));
    printf("  %d <= %.2f  -->  %s\n\n",
           composed_param,
           pow(20.0 + log2(5.0) + 1.0, 3.0),
           composed_param <= (int)pow(20.0 + log2(5.0) + 1.0, 3.0)
           ? "BOUND SATISFIED" : "BOUND VIOLATED");

    /* Lower bound implication */
    printf("--- Lower Bound Implication ---\n");
    printf("Since k-CLIQUE:\n");
    printf("  1. Is NP-hard (contains CLIQUE as special case)\n");
    printf("  2. Admits an OR-composition (disjoint union)\n");
    printf("  3. Has k' = max k_i (trivially polynomial)\n\n");
    printf("Bodlaender et al. (2009) THEOREM implies:\n");
    printf("  k-CLIQUE has NO polynomial kernel\n");
    printf("  (unless NP subseteq coNP/poly)\n\n");

    printf("This is the PROTOTYPICAL kernel lower bound.\n");

    /* Verify with the formal check */
    assert(kb_no_polynomial_kernel("k-CLIQUE", 10) == true);
    printf("\nVerified: kb_no_polynomial_kernel(\"k-CLIQUE\") = TRUE\n");

    /* Cleanup */
    for (int i = 0; i < num_instances; i++)
        kb_free(instances[i]);

    printf("\nExample complete.\n");
    return 0;
}
