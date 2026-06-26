/*============================================================================
 * demo_kernel_bounds.c — Interactive demonstration of kernel bound theorems
 *
 * Prints the complete kernel lower bound landscape:
 * all known methods, theorems, positive cases, and the conditional hierarchy.
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "or_composition.h"
#include "cross_composition.h"
#include "kernel_size_bound.h"
#include <stdio.h>

int main(void) {
    printf("\n");
    printf("************************************************************\n");
    printf("*  KERNEL LOWER BOUNDS — Complete Knowledge Demo           *\n");
    printf("*  Mini-Theory-of-Computation                              *\n");
    printf("************************************************************\n\n");

    kb_print_lower_bound_methods();
    printf("\n");

    kb_print_composition_theorems();
    printf("\n");

    kb_print_known_bounds();
    printf("\n");

    kb_print_conditional_hierarchy();
    printf("\n");

    orc_print_theorem();
    printf("\n");

    orc_print_proof_sketch();
    printf("\n");

    cc_print_hermelin_wu_theorem();
    printf("\n");

    cc_print_fortnow_santhanam_theorem();
    printf("\n");

    cc_print_implication_chain();
    printf("\n");

    ksb_print_comprehensive_table();
    printf("\n");

    printf("==========================================================\n");
    printf("KEY INSIGHT:\n");
    printf("  Kernel lower bounds reveal a fundamental tension in\n");
    printf("  parameterized complexity: preprocessing can reduce\n");
    printf("  instance size, but NOT arbitrarily. The composition\n");
    printf("  framework gives a systematic method to prove when\n");
    printf("  polynomial-sized kernels are impossible.\n\n");
    printf("  This connects parameterized complexity to classical\n");
    printf("  complexity via the NP subseteq coNP/poly barrier.\n");
    printf("==========================================================\n");

    return 0;
}
