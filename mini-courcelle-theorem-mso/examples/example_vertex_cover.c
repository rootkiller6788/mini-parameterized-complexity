/**
 * mini-courcelle-theorem-mso — Example 2: Vertex Cover
 *
 * Demonstrates EMSOL optimization: Minimum Vertex Cover on
 * bounded-treewidth graphs using Courcelle's theorem extension.
 */

#include <stdio.h>
#include <stdlib.h>
#include "../include/courcelle.h"

extern int mso_treewidth_upper_bound(const MSOGraph* g);
extern bool mso_brute_force_verify(const MSOFormula* phi, const MSOGraph* g);
extern double mso_emsol_optimize_full(const MSOFormula* phi, const MSOGraph* g,
                                       const TreeDecomp* td, bool maximize);

int main(void) {
    printf("═══════════════════════════════════════════════════════\n");
    printf("  Example 2: Minimum Vertex Cover via EMSOL\n");
    printf("═══════════════════════════════════════════════════════\n\n");

    /* Create test graphs */
    printf("=== Test Graphs ===\n\n");

    /* Path P5: min vertex cover = 2 (vertices 1,3) */
    MSOGraph* p5 = msg_create_path(5);
    printf("Path P5: |V|=5, |E|=4\n");
    printf("  Minimum vertex cover size = 2\n\n");

    /* Cycle C6: min vertex cover = 3 */
    MSOGraph* c6 = msg_create_cycle(6);
    printf("Cycle C6: |V|=6, |E|=6\n");
    printf("  Minimum vertex cover size = 3\n\n");

    /* Grid 2x3: min vertex cover = ? */
    MSOGraph* grid = msg_create_grid(2, 3);
    printf("Grid 2x3: |V|=6, |E|=7\n");
    printf("  Minimum vertex cover size = 3\n\n");

    /* Star S5: min vertex cover = 1 (center) */
    MSOGraph* star = msg_create(6, false);
    for (int i = 1; i < 6; i++) msg_add_edge(star, 0, i);
    printf("Star S6: |V|=6, |E|=5\n");
    printf("  Minimum vertex cover size = 1 (just the center)\n\n");

    /* Build MSO formulas */
    printf("=== MSO Formulas ===\n\n");

    /* Pure MSO vertex cover property */
    MSOFormula* vc_prop = mso_formula_vertex_cover();
    printf("Vertex Cover property (MSO):\n  ");
    mso_print(vc_prop);
    printf("\n");

    /* EMSOL optimization formula */
    MSOFormula* vc_emsol = mso_formula_min_vertex_cover_emsol();
    printf("Min Vertex Cover EMSOL:\n  ");
    mso_print(vc_emsol);
    printf("\n");
    printf("  Quantifiers: %d, EMSOL form: %s\n\n",
           mso_count_quantifiers(vc_emsol),
           mso_is_emsol(vc_emsol) ? "YES" : "NO");

    /* Evaluate on each graph */
    printf("=== EMSOL Optimization Results ===\n\n");

    MSOGraph* graphs[] = {p5, c6, grid, star};
    const char* names[] = {"P5", "C6", "Grid 2x3", "Star S6"};
    int expected[] = {2, 3, 3, 1};

    for (int i = 0; i < 4; i++) {
        int tw = mso_treewidth_upper_bound(graphs[i]);
        TreeDecomp* td = td_from_elimination(graphs[i]);

        double min_cover = mso_emsol_optimize_full(vc_emsol,
            graphs[i], td, false);

        printf("%s: treewidth≤%d, EMSOL min vertex cover ≈ %.0f",
               names[i], tw, min_cover);
        printf(" (expected %d)\n", expected[i]);

        td_free(td);
    }

    /* Verify with brute force on small graphs */
    printf("\n=== Brute-Force Verification ===\n\n");
    printf("P5: MSO brute force verify = %s\n",
           mso_brute_force_verify(vc_emsol, p5) ? "PASS" : "FAIL");

    /* Print theorem */
    printf("\n");
    courcelle_print_theorem_emsol();
    printf("\n");

    /* Cleanup */
    mso_free(vc_prop);
    mso_free(vc_emsol);
    msg_free(p5);
    msg_free(c6);
    msg_free(grid);
    msg_free(star);

    printf("Example 2 complete.\n");
    return 0;
}
