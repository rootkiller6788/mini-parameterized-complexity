#include "eth.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* Example 2: SAT Solving and ETH Lower Bounds
 *
 * Demonstrates:
 *   - Building CNF formulas
 *   - Solving with brute force and DPLL
 *   - Computing ETH-predicted lower bounds
 *   - Comparing algorithmic time to ETH predictions
 *
 * Build: make examples
 * Run:   build/example_example_sat
 */

static void solve_and_report(const char* name, CNFFormula* cnf) {
    printf("\n--- %s ---\n", name);
    printf("Variables: %d, Clauses: %d\n", cnf->n_vars, cnf->n_clauses);

    /* Brute force (small instances only) */
    bool sat_bf = sat_brute_force(cnf);
    printf("Brute force result: %s\n", sat_bf ? "SATISFIABLE" : "UNSATISFIABLE");

    /* DPLL */
    bool sat_dpll_result = sat_dpll(cnf);
    printf("DPLL result:        %s\n", sat_dpll_result ? "SATISFIABLE" : "UNSATISFIABLE");

    /* Count */
    uint64_t count = sat_count_brute_force(cnf);
    printf("Satisfying assignments: %llu\n", (unsigned long long)count);

    /* ETH lower bound */
    double eth_lb = eth_lower_bound_3sat(cnf->n_vars);
    printf("ETH 3SAT lower bound:   2^{%.2f} = %.0f operations\n",
           log2(eth_lb), eth_lb);

    double k_lb = eth_lower_bound_ksat(cnf->n_vars, 3);
    printf("ETH k-SAT lower bound:  2^{%.2f} = %.0f operations\n",
           log2(k_lb), k_lb);

    /* Check if brute force violates ETH (it doesn't — it IS the ETH baseline) */
    bool violates = eth_violates(exp2((double)cnf->n_vars), cnf->n_vars, 3);
    printf("Violates ETH: %s\n", violates ? "YES (would refute ETH!)" : "No (consistent with ETH)");
}

int main(void) {
    printf("==============================================================\n");
    printf("  mini-exponential-time-hypothesis — Example 2\n");
    printf("  SAT Solving and ETH Lower Bounds\n");
    printf("==============================================================\n");

    /* Example: satisfiable 3SAT instance */
    /* (x1 OR x2 OR x3) AND (NOT x1 OR x2 OR NOT x3) AND (x1 OR NOT x2 OR x3) */
    CNFFormula* cnf_sat = cnf_create(3, 3);
    Literal c1[] = {1, 2, 3};
    cnf_add_clause(cnf_sat, c1, 3);
    Literal c2[] = {-1, 2, -3};
    cnf_add_clause(cnf_sat, c2, 3);
    Literal c3[] = {1, -2, 3};
    cnf_add_clause(cnf_sat, c3, 3);
    solve_and_report("Satisfiable 3SAT instance", cnf_sat);
    cnf_free(cnf_sat);

    /* Example: unsatisfiable instance */
    /* (x1) AND (NOT x1) */
    CNFFormula* cnf_unsat = cnf_create(1, 2);
    Literal u1[] = {1};
    cnf_add_clause(cnf_unsat, u1, 1);
    Literal u2[] = {-1};
    cnf_add_clause(cnf_unsat, u2, 1);
    solve_and_report("Unsatisfiable instance", cnf_unsat);
    cnf_free(cnf_unsat);

    /* Example: random 3SAT with small n */
    printf("\n--- Random 3SAT (n=5, m=10) ---\n");
    CNFFormula* cnf_rand = cnf_random(5, 3, 10);
    printf("Random CNF: %d vars, %d clauses\n", cnf_rand->n_vars, cnf_rand->n_clauses);
    cnf_print(cnf_rand, stdout);
    bool sat_rand = sat_brute_force(cnf_rand);
    printf("Result: %s\n", sat_rand ? "SATISFIABLE" : "UNSATISFIABLE");
    if (sat_rand) {
        uint64_t cnt = sat_count_brute_force(cnf_rand);
        printf("Solutions: %llu out of %d possible\n",
               (unsigned long long)cnt, 1 << cnf_rand->n_vars);
    }
    cnf_free(cnf_rand);

    /* ETH benchmark: show how the lower bound grows with n */
    printf("\n--- ETH Lower Bounds vs. n ---\n");
    printf("  n    ETH-3SAT(2^{n/3})    ETH-kSAT(2^{n*(1-1/k)})\n");
    printf("  ---  -------------------  -------------------------\n");
    for (int n = 1; n <= 15; n++) {
        double lb3 = eth_lower_bound_3sat(n);
        double lbk = eth_lower_bound_ksat(n, 3);
        printf("  %-4d %-20.0f %-25.0f\n", n, lb3, lbk);
    }

    printf("\n==============================================================\n");
    printf("  Example 2 complete.\n");
    printf("  ETH predicts: 3SAT requires at least 2^{n/3} operations.\n");
    printf("  Brute force (2^n) is suboptimal; DPLL shows deduction helps.\n");
    printf("==============================================================\n");

    return 0;
}
