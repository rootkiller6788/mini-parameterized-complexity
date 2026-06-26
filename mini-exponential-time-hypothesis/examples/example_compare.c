#include "eth.h"
#include "eth_params.h"
#include "eth_reductions.h"
#include "eth_approx.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* Example 4: Comprehensive ETH Analysis
 *
 * Compares algorithm performance against ETH predictions,
 * demonstrates SETH-hardness tables, and shows fine-grained
 * lower bounds across multiple problem domains.
 *
 * Build: make examples
 * Run:   build/example_example_compare
 */

int main(void) {
    printf("==============================================================\n");
    printf("  mini-exponential-time-hypothesis — Example 4\n");
    printf("  Comprehensive ETH Analysis\n");
    printf("==============================================================\n\n");

    /* --- Part 1: Subexponential vs. Exponential --- */
    printf("--- Part 1: Subexponential Time Classification ---\n");
    printf("  T(n) = 2^{c * n^{delta}}\n");
    printf("  Subexponential iff delta < 1 (ETH asserts delta = 1 for 3SAT)\n\n");

    double deltas[] = {0.3, 0.5, 0.8, 0.99, 1.0, 1.2};
    for (int i = 0; i < 6; i++) {
        bool subexp = eth_is_subexponential(1.0, deltas[i]);
        printf("  delta=%.2f: %s\n", deltas[i],
               subexp ? "SUBEXP (would refute ETH)" : "EXPONENTIAL (ETH-consistent)");
    }

    /* --- Part 2: ETH Lower Bounds for Canonical Problems --- */
    printf("\n--- Part 2: ETH Lower Bounds (n=100, k=10) ---\n");
    double lb_3sat = eth_lower_bound_3sat(100);
    double lb_ksat = eth_lower_bound_ksat(100, 5);
    double lb_clique = eth_lower_bound_kclique(100, 10);
    double lb_vc = eth_lower_bound_vertex_cover(100, 10);
    double lb_dom = eth_lower_bound_kdomset(100, 10);

    printf("  Problem          ETH Lower Bound (ops)\n");
    printf("  ---------------- ----------------------\n");
    printf("  3SAT             2^{%.1f} = %.2e\n", log2(lb_3sat), lb_3sat);
    printf("  k-SAT (k=5)      2^{%.1f} = %.2e\n", log2(lb_ksat), lb_ksat);
    printf("  k-Clique         n^{k/3} = %.2e\n", lb_clique);
    printf("  Vertex Cover     2^{k}*n = %.2e\n", lb_vc);
    printf("  k-DomSet         n^{k/2} = %.2e\n", lb_dom);

    /* --- Part 3: SETH Fine-Grained Hardness --- */
    printf("\n--- Part 3: SETH-Based Fine-Grained Hardness ---\n");
    seth_print_hardness_table();

    /* --- Part 4: Exact Algorithm Records --- */
    printf("\n--- Part 4: Exact Exponential Algorithm History ---\n");
    exact_algo_print_history();

    /* --- Part 5: Inapproximability under Gap-ETH --- */
    printf("\n--- Part 5: Inapproximability under Gap-ETH ---\n");
    inapprox_print_table();

    /* --- Part 6: Parameterized Problem Table --- */
    printf("\n--- Part 6: Parameterized Problems under ETH ---\n");
    eth_print_param_table();

    /* --- Part 7: Algorithmic World Classification --- */
    printf("\n--- Part 7: Impagliazzo's Worlds vs ETH World ---\n");
    ETHWorld world = eth_classify_world();
    const char* world_names[] = {"Algorithmica", "ETH World", "SETH World", "Unknown"};
    printf("  Current conjectured world: %s\n", world_names[world]);
    printf("  ETH World = Cryptomania + ETH (P!=NP AND exponential lower bounds)\n");

    printf("\n==============================================================\n");
    printf("  Example 4 complete.\n");
    printf("  Key insight: ETH provides a unified framework for lower bounds\n");
    printf("  across exact algorithms, FPT, fine-grained complexity, and\n");
    printf("  hardness of approximation — all from the single hypothesis\n");
    printf("  that 3SAT requires exponential time.\n");
    printf("==============================================================\n");

    return 0;
}
