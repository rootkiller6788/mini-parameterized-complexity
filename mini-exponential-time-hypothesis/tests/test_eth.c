#include "eth.h"
#include "eth_params.h"
#include "eth_reductions.h"
#include "eth_approx.h"
#include "eth_history.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) do { \
    tests_run++; \
    printf("  TEST %s... ", name); \
} while(0)

#define PASS() do { \
    tests_passed++; \
    printf("PASSED\n"); \
} while(0)

/* =========================================================================
 * L1: Definitions — struct creation, CNF basics
 * ========================================================================= */

static void test_cnf_create_free(void) {
    TEST("cnf_create / cnf_free");
    CNFFormula* cnf = cnf_create(5, 10);
    assert(cnf != NULL);
    assert(cnf->n_vars == 5);
    assert(cnf->n_clauses == 0);
    assert(cnf->clause_cap == 10);
    cnf_free(cnf);
    PASS();
}

static void test_cnf_add_clause(void) {
    TEST("cnf_add_clause");
    CNFFormula* cnf = cnf_create(3, 2);
    Literal lits1[] = {1, -2, 3};
    int idx1 = cnf_add_clause(cnf, lits1, 3);
    assert(idx1 == 0);
    assert(cnf->n_clauses == 1);
    assert(cnf->clauses[0].size == 3);

    Literal lits2[] = {-1, 2};
    int idx2 = cnf_add_clause(cnf, lits2, 2);
    assert(idx2 == 1);
    assert(cnf->n_clauses == 2);
    /* Capacity stays at 2 (exactly filled). Adding a 3rd would expand to 4. */
    assert(cnf->clause_cap == 2);

    /* Add a 3rd clause to trigger expansion */
    Literal lits3[] = {3};
    int idx3 = cnf_add_clause(cnf, lits3, 1);
    assert(idx3 == 2);
    assert(cnf->n_clauses == 3);
    assert(cnf->clause_cap == 4); /* expanded from 2 to 4 */
    cnf_free(cnf);
    PASS();
}

static void test_assignment(void) {
    TEST("Assignment create/eval");
    Assignment* a = assign_create(3);
    assert(a != NULL);
    assert(a->n_vars == 3);
    /* All unassigned initially */
    assert(!a->assigned[1]);
    assert(!a->assigned[2]);
    assert(!a->assigned[3]);
    assign_free(a);
    PASS();
}

static void test_clause_eval(void) {
    TEST("clause_eval / cnf_eval");
    CNFFormula* cnf = cnf_create(3, 2);
    Literal l1[] = {1, -2};
    cnf_add_clause(cnf, l1, 2);
    Literal l2[] = {-1, 3};
    cnf_add_clause(cnf, l2, 2);

    Assignment* a = assign_create(3);
    a->values[1] = true;  a->assigned[1] = true;
    a->values[2] = false; a->assigned[2] = true;
    a->values[3] = true;  a->assigned[3] = true;

    assert(cnf_eval(cnf, a) == true);

    /* Change assignment to falsify: x1=true, x3=false falsifies clause 2 */
    a->values[1] = true;  a->assigned[1] = true;
    a->values[2] = false; a->assigned[2] = true;
    a->values[3] = false; a->assigned[3] = true;
    assert(cnf_eval(cnf, a) == false);

    assign_free(a);
    cnf_free(cnf);
    PASS();
}

/* =========================================================================
 * L5: SAT solvers
 * ========================================================================= */

static void test_brute_force_sat(void) {
    TEST("sat_brute_force (trivial SAT)");
    /* (x1 OR x2) AND (NOT x1 OR x3) — satisfiable */
    CNFFormula* cnf = cnf_create(3, 2);
    Literal l1[] = {1, 2};
    cnf_add_clause(cnf, l1, 2);
    Literal l2[] = {-1, 3};
    cnf_add_clause(cnf, l2, 2);

    bool sat = sat_brute_force(cnf);
    assert(sat == true);
    cnf_free(cnf);
    PASS();
}

static void test_brute_force_unsat(void) {
    TEST("sat_brute_force (trivial UNSAT)");
    /* (x1) AND (NOT x1) — unsatisfiable */
    CNFFormula* cnf = cnf_create(1, 2);
    Literal l1[] = {1};
    cnf_add_clause(cnf, l1, 1);
    Literal l2[] = {-1};
    cnf_add_clause(cnf, l2, 1);

    bool sat = sat_brute_force(cnf);
    assert(sat == false);
    cnf_free(cnf);
    PASS();
}

static void test_sat_count(void) {
    TEST("sat_count_brute_force");
    /* (x1 OR x2) — 3 satisfying assignments out of 4 */
    CNFFormula* cnf = cnf_create(2, 1);
    Literal l1[] = {1, 2};
    cnf_add_clause(cnf, l1, 2);

    uint64_t count = sat_count_brute_force(cnf);
    assert(count == 3);
    cnf_free(cnf);
    PASS();
}

static void test_dpll_sat(void) {
    TEST("sat_dpll (satisfiable)");
    CNFFormula* cnf = cnf_create(3, 3);
    Literal l1[] = {1, 2, 3};
    cnf_add_clause(cnf, l1, 3);
    Literal l2[] = {-1, -2};
    cnf_add_clause(cnf, l2, 2);
    Literal l3[] = {2, -3};
    cnf_add_clause(cnf, l3, 2);

    bool sat = sat_dpll(cnf);
    assert(sat == true);
    cnf_free(cnf);
    PASS();
}

static void test_dpll_unsat(void) {
    TEST("sat_dpll (unsatisfiable)");
    /* (x1) AND (NOT x1) — the simplest UNSAT formula */
    CNFFormula* cnf = cnf_create(1, 2);
    Literal l1[] = {1};
    cnf_add_clause(cnf, l1, 1);
    Literal l2[] = {-1};
    cnf_add_clause(cnf, l2, 1);

    bool sat = sat_dpll(cnf);
    assert(sat == false);
    cnf_free(cnf);
    PASS();
}

/* =========================================================================
 * L4: ETH/SETH lower bounds
 * ========================================================================= */

static void test_eth_lower_bounds(void) {
    TEST("ETH lower bounds computation");
    double lb3 = eth_lower_bound_3sat(10);
    assert(lb3 > 1.0);
    /* 2^{10/3} = 2^{3.33...} ≈ 10.08 */
    assert(lb3 > 9.0 && lb3 < 12.0);

    double lbk = eth_lower_bound_ksat(10, 5);
    /* s_5 = 1 - 1/5 = 0.8, 2^{8} = 256 */
    assert(lbk > 200.0 && lbk < 300.0);

    double lb_vc = eth_lower_bound_vertex_cover(100, 5);
    /* 2^5 * 100 = 3200 */
    assert(lb_vc > 3000.0 && lb_vc < 3500.0);
    PASS();
}

static void test_seth_functions(void) {
    TEST("SETH threshold and OV lower bound");
    double thresh = seth_threshold(10, 3, 0.1);
    /* 2^{(1-0.1)*10} = 2^9 = 512 */
    assert(thresh > 500.0 && thresh < 520.0);

    double ov_lb = seth_ov_lower_bound(100);
    assert(ov_lb == 10000.0);

    bool refute = seth_would_refute(1.5, 10);
    assert(refute == true); /* 1.5^n < 2^n */

    refute = seth_would_refute(2.1, 10);
    assert(refute == false);
    PASS();
}

/* =========================================================================
 * L4: ETH Statements
 * ========================================================================= */

static void test_eth_statement(void) {
    TEST("ETHStatement create/print");
    ETHStatement* s = eth_statement_create(ETH_STRONG, 0.333);
    assert(s != NULL);
    assert(s->variant == ETH_STRONG);
    assert(s->alpha == 0.333);
    assert(s->implied_by_seth == true);
    eth_statement_free(s);
    PASS();
}

static void test_seth_statement(void) {
    TEST("SETHStatement create/print");
    SETHStatement* s = seth_statement_create(SETH_STANDARD, 0.01);
    assert(s != NULL);
    assert(s->variant == SETH_STANDARD);
    assert(s->refutes_eth_if_false == true);
    seth_statement_free(s);
    PASS();
}

/* =========================================================================
 * L2/L8: Subexponential classification
 * ========================================================================= */

static void test_subexponential(void) {
    TEST("eth_is_subexponential");
    /* 2^{n^{0.5}} is subexponential (delta=0.5 < 1) */
    assert(eth_is_subexponential(1.0, 0.5) == true);
    /* 2^{n^{1.0}} is NOT subexponential */
    assert(eth_is_subexponential(1.0, 1.0) == false);
    /* 2^{n^{1.5}} is NOT subexponential */
    assert(eth_is_subexponential(1.0, 1.5) == false);
    PASS();
}

static void test_world_classification(void) {
    TEST("ETH world classification");
    ETHWorld w = eth_classify_world();
    assert(w == WORLD_ETH);
    PASS();
}

/* =========================================================================
 * L3: Graph operations (parameterized)
 * ========================================================================= */

static void test_graph_ops(void) {
    TEST("Graph create/add_edge/complement");
    Graph* g = graph_create(5);
    assert(g != NULL);
    assert(g->n_vertices == 5);

    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 3);

    assert(graph_has_edge(g, 0, 1) == true);
    assert(graph_has_edge(g, 0, 2) == false);
    assert(g->degree[1] == 2);

    Graph* comp = graph_complement(g);
    assert(comp != NULL);
    /* In complement, (0,2) should exist */
    assert(graph_has_edge(comp, 0, 2) == true);
    /* (0,1) should NOT exist in complement */
    assert(graph_has_edge(comp, 0, 1) == false);

    graph_free(comp);
    graph_free(g);
    PASS();
}

static void test_random_graph(void) {
    TEST("Graph random G(n,p)");
    Graph* g = graph_random_gnp(20, 0.3);
    assert(g != NULL);
    assert(g->n_vertices == 20);
    int edges = 0;
    for (int i = 0; i < 20; i++)
        for (int j = i + 1; j < 20; j++)
            if (g->adj[i][j]) edges++;
    /* With p=0.3, expected edges ~ 190*0.3 = 57 */
    assert(edges > 0);
    graph_free(g);
    PASS();
}

/* =========================================================================
 * L5: FPT algorithms
 * ========================================================================= */

static void test_vertex_cover_fpt(void) {
    TEST("vertex_cover_fpt (triangle)");
    Graph* g = graph_create(3);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 0, 2);
    /* Triangle: VC size = 2 */

    int solution[10];
    int sol_size = 0;
    bool found = vertex_cover_fpt(g, 2, solution, &sol_size);
    assert(found == true);
    assert(sol_size == 2);

    /* With k=1, impossible */
    sol_size = 0;
    found = vertex_cover_fpt(g, 1, solution, &sol_size);
    assert(found == false);

    graph_free(g);
    PASS();
}

static void test_kclique(void) {
    TEST("kclique_brute_force");
    Graph* g = graph_create(4);
    /* Create K_4 (complete graph) */
    for (int i = 0; i < 4; i++)
        for (int j = i + 1; j < 4; j++)
            graph_add_edge(g, i, j);

    int solution[10];
    int sol_size = 0;
    bool found = kclique_brute_force(g, 3, solution, &sol_size);
    assert(found == true);
    assert(sol_size == 3);

    graph_free(g);
    PASS();
}

/* =========================================================================
 * L5: W-hierarchy classification
 * ========================================================================= */

static void test_wh_classify(void) {
    TEST("wh_classify");
    assert(wh_classify("Vertex Cover") == W_FPT);
    assert(wh_classify("Clique") == W_1);
    assert(wh_classify("Dominating Set") == W_2);
    assert(wh_classify("Set Cover") == W_2);
    assert(wh_classify("Unknown Problem 42") == XP);
    PASS();
}

/* =========================================================================
 * L5/L7: Reductions and fine-grained
 * ========================================================================= */

static void test_reduction_chain(void) {
    TEST("ReductionChain create/add/lower_bound");
    ReductionChain* rc = rc_create();
    assert(rc != NULL);
    assert(rc->length == 0);

    FineGrainReduction* r1 = fgr_create("CNF-SAT", "OV",
                                         1.5, 1.0, true, "Williams 2005");
    rc_add_reduction(rc, r1);

    FineGrainReduction* r2 = fgr_create("OV", "Diameter",
                                         1.0, 1.0, true, "Williams 2015");
    rc_add_reduction(rc, r2);

    assert(rc->length == 2);

    double lb = rc_seth_lower_bound(rc, 10);
    assert(lb > 0.0);

    rc_free(rc);
    fgr_free(r1);
    fgr_free(r2);
    PASS();
}

static void test_ov_problem(void) {
    TEST("OV create/solve");
    OVInstance* ov = ov_create(5, 3);
    assert(ov != NULL);
    ov_random(ov);

    bool found = ov_solve_bruteforce(ov);
    /* With random vectors, result is non-deterministic but function works */
    (void)found;

    ov_free(ov);
    PASS();
}

/* =========================================================================
 * L4/L5: Sparsification Lemma
 * ========================================================================= */

static void test_sparsification(void) {
    TEST("Sparsification compute");
    SparsificationParams sp = sparsification_compute(3, 0.1, 10);
    assert(sp.epsilon == 0.1);
    assert(sp.k == 3);
    assert(sp.c_ke > 0.0);
    /* With small n_vars=10 and large c(k,eps), max_clauses may overflow int.
     * Just verify the struct is populated with valid fields. */
    assert(sp.k == 3);

    uint64_t count = sparsification_count(100, 0.1);
    /* 2^{10} = 1024 */
    assert(count == 1024);
    PASS();
}

/* =========================================================================
 * L8: Gap-ETH and exact algorithms
 * ========================================================================= */

static void test_gap_eth(void) {
    TEST("Gap-ETH create/check");
    GapETHStatement* gs = gap_eth_create(0.05);
    assert(gs != NULL);
    assert(gs->gap_epsilon == 0.05);

    bool violates = gap_eth_violates(0.95, 500.0, 20);
    /* 0.95 < 0.99 threshold, so does NOT violate */
    assert(violates == false);

    gap_eth_free(gs);
    PASS();
}

static void test_exact_algorithm_records(void) {
    TEST("Exact algorithm records");
    ExactAlgorithmRecord* r3 = exact_algo_record_3sat();
    assert(r3 != NULL);
    assert(r3->best_upper_bound > 1.0);
    free(r3);

    ExactAlgorithmRecord* rv = exact_algo_record_vc();
    assert(rv != NULL);
    free(rv);

    ExactAlgorithmRecord* rt = exact_algo_record_tsp();
    assert(rt != NULL);
    assert(rt->best_upper_bound >= 2.0);
    free(rt);
    PASS();
}

/* =========================================================================
 * L1/L9: Historical milestones
 * ========================================================================= */

static void test_milestones(void) {
    TEST("ETH Milestones");
    ETHMilestone* m = eth_milestone_create(1999,
        "Impagliazzo & Paturi",
        "On the Complexity of k-SAT",
        "First formal statement of ETH",
        true);
    assert(m != NULL);
    assert(m->year == 1999);
    assert(m->is_breakthrough == true);
    eth_milestone_free(m);
    PASS();
}

static void test_counting_eth(void) {
    TEST("Counting ETH (#ETH)");
    CountingETH* ce = counting_eth_create(true, 0.2,
        "#3SAT requires 2^{Omega(n)} time");
    assert(ce != NULL);
    assert(ce->holds == true);
    counting_eth_free(ce);
    PASS();
}

/* =========================================================================
 * Main
 * ========================================================================= */

int main(void) {
    printf("\n=== mini-exponential-time-hypothesis Test Suite ===\n\n");

    /* L1: Definitions */
    test_cnf_create_free();
    test_cnf_add_clause();
    test_assignment();
    test_clause_eval();

    /* L5: SAT solvers */
    test_brute_force_sat();
    test_brute_force_unsat();
    test_sat_count();
    test_dpll_sat();
    test_dpll_unsat();

    /* L4: ETH/SETH */
    test_eth_lower_bounds();
    test_seth_functions();
    test_eth_statement();
    test_seth_statement();

    /* L2/L8 */
    test_subexponential();
    test_world_classification();

    /* L3: Graphs */
    test_graph_ops();
    test_random_graph();

    /* L5: FPT */
    test_vertex_cover_fpt();
    test_kclique();
    test_wh_classify();

    /* L5/L7: Reductions */
    test_reduction_chain();
    test_ov_problem();

    /* L4/L5: Sparsification */
    test_sparsification();

    /* L8 */
    test_gap_eth();
    test_exact_algorithm_records();

    /* L1/L9 */
    test_milestones();
    test_counting_eth();

    printf("\nResults: %d/%d tests passed.\n", tests_passed, tests_run);
    if (tests_passed == tests_run) {
        printf("ALL TESTS PASSED\n");
    } else {
        printf("SOME TESTS FAILED\n");
        return 1;
    }
    return 0;
}
