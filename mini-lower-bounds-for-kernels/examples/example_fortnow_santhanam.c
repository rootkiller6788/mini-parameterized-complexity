/*============================================================================
 * example_fortnow_santhanam.c
 *
 * L6/L8: Demonstrates the Fortnow-Santhanam (2011) AND-Distillation barrier
 * and Dell-van Melkebeek (2014) SETH-based lower bounds.
 *
 * Fortnow-Santhanam: AND-distillation for NP-complete problems is
 * impossible unless NP subseteq coNP/poly.
 *
 * Dell-van Melkebeek: d-CNF-SAT cannot be sparsified to O(n^{d-epsilon})
 * clauses under SETH, giving TIGHT kernel lower bounds.
 *
 * This example computes the SETH-based kernel lower bound for d-CNF-SAT
 * and compares it with the composition-based bounds.
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "cross_composition.h"
#include "kernel_size_bound.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>

int main(void) {
    printf("============================================================\n");
    printf("EXAMPLE: Fortnow-Santhanam + Dell-van Melkebeek\n");
    printf("============================================================\n\n");

    /* Part 1: Fortnow-Santhanam (2011) AND-Distillation */
    printf("=== Part 1: AND-Distillation Barrier ===\n\n");

    printf("Fortnow & Santhanam (2011) proved:\n");
    printf("  If an NP-complete problem admits AND-distillation,\n");
    printf("  then NP subseteq coNP/poly (the PH collapses).\n\n");

    printf("Checking AND-compression for NP-complete problems:\n");
    int and_test_cases[][3] = {
        {10, 100, 50},    /* 10 instances, size 100 -> compressed 50 */
        {100, 200, 1000}, /* 100 instances, size 200 -> compressed 1000 */
        {5, 50, 200},     /* 5 instances, size 50 -> compressed 200 */
    };
    for (int i = 0; i < 3; i++) {
        int t = and_test_cases[i][0];
        int isize = and_test_cases[i][1];
        int csize = and_test_cases[i][2];
        bool violation = cc_fortnow_santhanam_violation(
            t, isize, csize, true);
        printf("  t=%d, |x|=%d, compressed=%d -> %s\n",
               t, isize, csize,
               violation ? "BARRIER VIOLATED!" : "OK");
    }
    printf("  (Barrier violated = AND-distillation impossible)\n\n");

    cc_print_fortnow_santhanam_theorem();

    /* Part 2: Dell-van Melkebeek (2014) SETH-based sparsification */
    printf("=== Part 2: Dell-van Melkebeek SETH Bounds ===\n\n");

    printf("Dell & van Melkebeek (2014) proved TIGHT lower bounds:\n");
    printf("  d-CNF-SAT cannot be compressed to O(n^{d-epsilon}) clauses\n");
    printf("  under the Strong Exponential Time Hypothesis (SETH).\n\n");

    printf("Sparsification thresholds for d-CNF-SAT:\n");
    for (int d = 3; d <= 6; d++) {
        double threshold = ksb_dcnf_sat_sparsification_bound(d);
        printf("  d=%d: threshold = n^{%.1f}\n", d, threshold);
    }
    printf("\n");

    /* Test specific compression attempts */
    printf("Testing compression attempts against SETH barrier:\n");
    printf("  (n=vars, compressed=#clauses, d=CNF-width)\n\n");

    struct { int n, compressed, d; bool expect; } tests[] = {
        {100, 500,     3, true},   /* 500 < 100^{2.9} ~= 63096 -> violates */
        {100, 100000,  3, false},  /* 100000 > 63096 -> OK */
        {200, 2000,    4, true},   /* 2000 < 200^{3.9} -> violates */
        {50,  100,     5, true},   /* 100 < 50^{4.9} ~= 2819502 -> violates */
        {10,  500,     3, false},  /* 500 > 10^{2.9} ~= 794 -> OK */
    };

    for (int i = 0; i < 5; i++) {
        bool result = ksb_violates_seth_barrier(
            tests[i].n, tests[i].compressed, tests[i].d);
        printf("  n=%3d, clauses=%6d, d=%d -> %s (expected: %s)\n",
               tests[i].n, tests[i].compressed, tests[i].d,
               result ? "VIOLATES" : "OK",
               tests[i].expect ? "VIOLATES" : "OK");
        assert(result == tests[i].expect);
    }

    /* Part 3: k-PATH tight bound */
    printf("\n=== Part 3: k-PATH Tight Bound ===\n\n");
    printf("k-PATH has no O(k^{2-epsilon}) kernel under SETH\n");
    printf("(Dell-van Melkebeek 2014).\n\n");

    struct { int k; long proposed; bool expect; } kpath_tests[] = {
        {50,  100,  true},   /* 100 < 50^{1.9} ~= 1778 -> violates */
        {50,  3000, false},  /* 3000 > 1778 -> OK */
        {100, 200,  true},   /* 200 < 100^{1.9} ~= 6309 -> violates */
        {100, 10000,false},  /* 10000 > 6309 -> OK */
    };

    for (int i = 0; i < 4; i++) {
        bool result = ksb_kpath_seth_lower_bound(
            kpath_tests[i].k, kpath_tests[i].proposed);
        printf("  k=%3d, proposed kernel=%5ld -> %s (expected: %s)\n",
               kpath_tests[i].k, kpath_tests[i].proposed,
               result ? "VIOLATES" : "OK",
               kpath_tests[i].expect ? "VIOLATES" : "OK");
        assert(result == kpath_tests[i].expect);
    }

    /* Part 4: Comparison with composition-based bounds */
    printf("\n=== Part 4: Comparison of Lower Bound Techniques ===\n\n");
    printf("Technique                 Assumption     Strength\n");
    printf("------------------------  ------------   --------\n");
    printf("OR-Composition            NP not in      Gold standard\n");
    printf("  (Bodlaender 2009)       coNP/poly      for kernel LB\n");
    printf("Cross-Composition         NP not in      Most widely\n");
    printf("  (Hermelin-Wu 2012)     coNP/poly      applicable\n");
    printf("AND-Distillation          NP not in      Rules out AND\n");
    printf("  (Fortnow-Santhanam)    coNP/poly      compression \n");
    printf("SETH Sparsification       SETH           TIGHT bounds\n");
    printf("  (Dell-van Melkebeek)                   (no epsilon gap)\n");

    printf("\nExample complete. All assertions passed.\n");
    return 0;
}
