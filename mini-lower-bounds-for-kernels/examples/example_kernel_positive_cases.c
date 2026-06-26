/*============================================================================
 * example_kernel_positive_cases.c
 *
 * L6: Demonstrates problems that DO have polynomial kernels.
 *
 * Contrasts with the lower bound examples. Shows the constructive
 * kernelization algorithms (expressed as size bounds) for:
 *   - VERTEX COVER: 2k kernel (Nemhauser-Trotter 1975)
 *   - FEEDBACK VERTEX SET: O(k^2) kernel (Thomassé 2010)
 *   - k-CYCLE: O(k^2 log k)
 *   - CLUSTER EDITING: O(k^2)
 *   - d-HITTING SET: O(k^{d-1})
 *
 * Also demonstrates the KernelSizeDatabase for tracking known bounds.
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "kernel_size_bound.h"
#include "parameterized_problem.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

int main(void) {
    printf("============================================================\n");
    printf("EXAMPLE: Problems WITH Polynomial Kernels\n");
    printf("============================================================\n\n");

    /* Display the comprehensive bounds table */
    ksb_print_comprehensive_table();

    /* Part 1: Individual kernel size computations */
    printf("=== Part 1: Individual Kernel Size Computations ===\n\n");

    struct {
        const char* name;
        int n, k;
        long (*size_func)(int, int);
        const char* expected;
    } cases[] = {
        {"VERTEX COVER",        1000, 10, ksb_vertex_cover_size, "2k"},
        {"FEEDBACK VERTEX SET", 5000, 5,  ksb_feedback_vertex_set_size, "4k^2"},
        {"k-CYCLE",             800,  6,  ksb_cycle_size, "O(k^2 log k)"},
        {"CLUSTER EDITING",     600,  4,  ksb_cluster_editing_size, "4k^2+2k"},
        {"MAX LEAF SP. TREE",   400,  8,  ksb_max_leaf_spanning_tree_size, "3.75k"},
    };

    for (int i = 0; i < 5; i++) {
        long size = cases[i].size_func(cases[i].n, cases[i].k);
        printf("  %-22s  n=%-5d k=%-3d  kernel<=%-6ld  [%s]\n",
               cases[i].name, cases[i].n, cases[i].k,
               size, cases[i].expected);
        assert(size > 0);
    }

    /* Part 2: The database approach */
    printf("\n=== Part 2: KernelSizeDatabase ===\n\n");

    KernelSizeDatabase* db = ksd_create();
    ksb_populate_known_bounds(db);
    ksd_print_all(db);

    printf("\n  Poly kernels: %d / %d\n",
           ksd_count_poly_kernels(db), db->count);
    printf("  No poly kernel: %d\n", ksd_count_no_poly_kernels(db));

    /* Lookups */
    printf("\n  Lookup tests:\n");
    KernelSizeRecord* vc = ksd_lookup(db, "VERTEX COVER");
    printf("    VERTEX COVER: upper=%ld, poly=%s\n",
           vc ? vc->upper_bound_size : -1,
           vc && vc->upper_is_polynomial ? "YES" : "?");
    assert(vc != NULL && vc->upper_is_polynomial);

    KernelSizeRecord* clq = ksd_lookup(db, "CLIQUE");
    printf("    k-CLIQUE: lower=%ld, assumption=%s\n",
           clq ? clq->lower_bound_size : -1,
           clq && clq->lower_assumption ? clq->lower_assumption : "?");
    assert(clq != NULL && clq->lower_assumption != NULL);

    ksd_free(db);

    /* Part 3: The Kernelization Frontier */
    printf("\n=== Part 3: The Kernelization Frontier ===\n\n");
    printf("Problems WITH polynomial kernels tend to have:\n");
    printf("  - Local structure (deletion distance, cover size)\n");
    printf("  - Small separators or bounded treewidth-like properties\n");
    printf("  - Reduction rules that remove irrelevant parts\n\n");

    printf("Problems WITHOUT polynomial kernels tend to:\n");
    printf("  - Ask about existence of large substructures (cliques, paths)\n");
    printf("  - Have global connectivity requirements\n");
    printf("  - Admit OR-compositions via disjoint union\n\n");

    printf("THE KERNELIZATION FRONTIER:\n");
    printf("  The exact boundary between problems with and without\n");
    printf("  polynomial kernels is an active research area.\n");
    printf("  Known to be related to:\n");
    printf("    - Existence of AND/OR/CROSS compositions\n");
    printf("    - Monotone/anti-monotone property\n");
    printf("    - Subgraph isomorphism characterizations\n");

    /* Part 4: d-Hitting Set parameterized kernel */
    printf("\n=== Part 4: d-Hitting Set — d-dependent kernel ===\n\n");
    for (int d = 2; d <= 5; d++) {
        long size = ksb_d_hitting_set_size(10000, 10, d);
        printf("  d=%d: O(k^{%d}) kernel, upper = %ld\n", d, d-1, size);
        assert(size > 0);
    }
    printf("\n  Lower bound: no O(k^{d-1-epsilon}) kernel under SETH\n");
    printf("  (Dell-van Melkebeek 2014).\n");
    printf("  This is a RARE case of MATCHING upper and lower bounds!\n");

    printf("\nExample complete.\n");
    return 0;
}
