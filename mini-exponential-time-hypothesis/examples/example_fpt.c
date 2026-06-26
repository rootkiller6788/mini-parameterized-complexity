#include "eth.h"
#include "eth_params.h"
#include <stdio.h>
#include <stdlib.h>

/* Example 3: FPT Algorithms and ETH Lower Bounds
 *
 * Demonstrates parameterized complexity under ETH:
 *   - Bounded search tree for Vertex Cover (FPT)
 *   - k-Clique enumeration (W[1]-hard, ETH lower bound)
 *   - W-hierarchy classification
 *   - ETH-FPT consistency checking
 *
 * Build: make examples
 * Run:   build/example_example_fpt
 */

int main(void) {
    printf("==============================================================\n");
    printf("  mini-exponential-time-hypothesis — Example 3\n");
    printf("  FPT Algorithms under the Exponential Time Hypothesis\n");
    printf("==============================================================\n\n");

    /* --- Part 1: Vertex Cover (FPT) --- */
    printf("--- Part 1: Vertex Cover — An FPT Problem ---\n");
    printf("  (ETH says VC has no 2^{o(k)}*n^{O(1)} algorithm)\n\n");

    /* Build a path graph P_4: 0-1-2-3 */
    Graph* g = graph_create(4);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 3);
    printf("Graph: P_4 (path of length 3)\n");
    graph_print(g, stdout);

    for (int k = 0; k <= 3; k++) {
        int solution[10];
        int sol_size = 0;
        bool found = vertex_cover_fpt(g, k, solution, &sol_size);
        printf("k=%d: %s", k, found ? "YES, cover =" : "NO");
        if (found) {
            for (int i = 0; i < sol_size; i++) printf(" %d", solution[i]);
        }
        printf("\n");
    }
    printf("(P_4 minimum VC = 2: vertices {0,2} or {1,3})\n\n");
    graph_free(g);

    /* --- Part 2: k-Clique (W[1]-hard) --- */
    printf("--- Part 2: k-Clique — A W[1]-hard Problem ---\n");
    printf("  (ETH says k-Clique requires n^{Omega(k)} time)\n\n");

    /* Build a graph with a 3-clique (triangle on vertices 0,1,2)
     * plus an extra vertex 3 connected to 2 but not 0,1 */
    Graph* g2 = graph_create(4);
    graph_add_edge(g2, 0, 1);
    graph_add_edge(g2, 1, 2);
    graph_add_edge(g2, 0, 2); /* triangle 0-1-2 */
    graph_add_edge(g2, 2, 3); /* extra edge */
    printf("Graph with triangle (0,1,2) + extra vertex 3\n");
    graph_print(g2, stdout);

    for (int k = 2; k <= 4; k++) {
        int solution[10];
        int sol_size = 0;
        bool found = kclique_brute_force(g2, k, solution, &sol_size);
        printf("k=%d clique: %s", k, found ? "YES, vertices =" : "NO");
        if (found) {
            for (int i = 0; i < sol_size; i++) printf(" %d", solution[i]);
        }
        printf("\n");
    }

    double eth_lb = eth_lower_bound_kclique(4, 3);
    printf("ETH lower bound for 3-clique on 4 vertices: %.1f operations\n", eth_lb);
    graph_free(g2);

    /* --- Part 3: W-Hierarchy Classification --- */
    printf("\n--- Part 3: W-Hierarchy Classification ---\n");
    const char* problems[] = {
        "Vertex Cover", "Clique", "Dominating Set",
        "Set Cover", "Feedback Vertex Set", "Hitting Set"
    };
    const char* w_names[] = {"FPT", "W[1]", "W[2]", "W[3]", "W[t]", "W[SAT]", "W[P]", "XP"};
    for (int i = 0; i < 6; i++) {
        WHierarchyLevel w = wh_classify(problems[i]);
        printf("  %-25s -> %s\n", problems[i], w_names[w]);
    }

    /* --- Part 4: ETH-FPT Consistency --- */
    printf("\n--- Part 4: ETH-FPT Consistency Check ---\n");
    printf("  W[1]-hard problems with polynomial n-exponent -> refute ETH\n");
    bool consistent = eth_fpt_consistency(W_1, 2.0, 0.5);
    printf("  W[1] + n^{0.5}: consistent? %s\n", consistent ? "NO (refutes ETH)" : "YES");

    printf("\n==============================================================\n");
    printf("  Example 3 complete.\n");
    printf("  Key insight: ETH separates FPT problems (Vertex Cover)\n");
    printf("  from W[1]-hard problems (Clique) by predicting lower bounds.\n");
    printf("==============================================================\n");

    return 0;
}
