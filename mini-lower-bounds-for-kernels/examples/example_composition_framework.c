/*============================================================================
 * example_composition_framework.c
 *
 * L5/L6: Complete composition framework demonstration.
 *
 * Walks through the full machinery for proving a kernel lower bound:
 *   1. Identify an NP-hard (unparameterized) problem A
 *   2. Construct a cross-composition from A to parameterized problem B
 *   3. Verify the parameter bound
 *   4. Apply the Hermelin-Wu theorem
 *   5. Conclude that B has no polynomial kernel
 *
 * Demonstrates cross-composition from HITTING SET to k-DOMINATING SET,
 * one of the most important kernel lower bound results.
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "or_composition.h"
#include "cross_composition.h"
#include "kernel_size_bound.h"
#include "parameterized_problem.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>

int main(void) {
    printf("============================================================\n");
    printf("EXAMPLE: Complete Composition Framework\n");
    printf("============================================================\n\n");

    /* Step 1: The source problem — HITTING SET (NP-hard) */
    printf("Step 1: Source problem A = HITTING SET (NP-complete)\n");
    printf("  Input: universe U, collection S of subsets, integer h\n");
    printf("  Question: exists H subset of U, |H| <= h, H hits all sets?\n\n");

    /* Step 2: The target problem — k-DOMINATING SET */
    printf("Step 2: Target problem B = k-DOMINATING SET\n");
    printf("  Parameter: k = solution size\n");
    printf("  Question: exists dominating set of size <= k?\n\n");

    /* Step 3: Construct cross-composition */
    printf("Step 3: Cross-composition construction\n");
    int nelem = 10, nsets = 15, hitting_k = 3, t = 5;
    int out_verts = 0, out_param = 0;

    cc_hittingset_to_dominatingset(nelem, nsets, hitting_k, t,
                                    &out_verts, &out_param);
    printf("  Input: %d Hitting Set instances\n", t);
    printf("    Each: %d elements, %d sets, h=%d\n",
           nelem, nsets, hitting_k);
    printf("  Output: Dominating Set instance\n");
    printf("    Graph vertices: %d\n", out_verts);
    printf("    Parameter k: %d\n", out_param);

    /* Step 4: Verify parameter bound */
    printf("\nStep 4: Verify parameter bound\n");
    printf("  Condition: k' <= poly(max|xi| + log t)\n");
    double max_enc_size = (double)(nelem * nsets);
    double log_t = log2((double)t);
    double base = max_enc_size + log_t + 1.0;
    double poly_bound = base * base * base;
    printf("  max|xi| ~= %.0f, log t = %.2f\n", max_enc_size, log_t);
    printf("  poly_bound = %.0f, k' = %d\n", poly_bound, out_param);
    printf("  %d <= %.0f -> %s\n\n",
           out_param, poly_bound,
           out_param <= (int)poly_bound ? "BOUND SATISFIED" : "BOUND CHECK FAILED");

    /* Step 5: Apply the theorem */
    printf("Step 5: Apply Hermelin-Wu (2012) Theorem\n");
    printf("  Since HITTING SET is NP-complete and cross-composes\n");
    printf("  to k-DOMINATING SET, the theorem implies:\n\n");

    cc_print_hermelin_wu_theorem();

    /* Step 6: Verify with the database */
    printf("\nStep 6: Verify in known bounds database\n");
    assert(kb_no_polynomial_kernel("k-DOMINATING SET", 10) == true);
    printf("  kb_no_polynomial_kernel: TRUE (verified)\n\n");

    /* Step 7: Show the full implication chain */
    printf("Step 7: Full implication chain\n");
    cc_print_implication_chain();

    /* Step 8: Contrast with a positive case */
    printf("--- Contrast: Problems WITH polynomial kernels ---\n");
    int vc_kernel = kb_vertex_cover_kernel_size(1000, 10);
    printf("  VERTEX COVER: n=1000, k=10 -> kernel size = %d (2k)\n",
           vc_kernel);
    assert(vc_kernel == 20);

    int fvs_kernel = kb_fvs_kernel_size_upper(10000, 5);
    printf("  FEEDBACK VERTEX SET: n=10000, k=5 -> kernel <= %d (4k^2)\n",
           fvs_kernel);

    printf("\nThe kernelization frontier separates these classes:\n");
    printf("  - Problems WITH poly kernels: structural graph parameters\n");
    printf("  - Problems WITHOUT poly kernels: dense substructure problems\n\n");

    printf("Example complete.\n");
    return 0;
}
