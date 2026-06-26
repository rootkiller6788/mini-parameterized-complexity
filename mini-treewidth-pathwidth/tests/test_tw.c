#include "treewidth.h"
#include "pathwidth.h"
#include "tw_dp.h"
#include "tw_graph_utils.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static int tests_run = 0;
static int tests_passed = 0;
#define TEST(name) tests_run++; printf("  %s ... ", name)
#define PASS() tests_passed++; printf("PASS\n")
#define CHECK(cond) do { if (!(cond)) { printf("FAIL at %s:%d\n", __FILE__, __LINE__); return; } } while(0)

/* L1: Graph creation and basic operations */
void test_graph_create(void) {
    TEST("graph_create");
    TWGraph* g = twg_create(5);
    CHECK(g != NULL);
    CHECK(g->n == 5);
    CHECK(g->m == 0);
    twg_add_edge(g, 0, 1);
    twg_add_edge(g, 1, 2);
    CHECK(g->m == 2);
    CHECK(twg_has_edge(g, 0, 1));
    CHECK(twg_has_edge(g, 1, 0));
    CHECK(!twg_has_edge(g, 0, 2));
    twg_free(g);
    PASS();
}

/* L1: Tree decomposition creation */
void test_td_create(void) {
    TEST("td_create");
    TreeDecomposition* td = td_create();
    CHECK(td != NULL);
    CHECK(td_get_width(td) == 0);
    td_free(td);
    PASS();
}

/* L5: Treewidth of simple graphs */
void test_treewidth_simple(void) {
    TEST("treewidth_tree");
    CHECK(tw_of_tree(10) == 1);
    CHECK(tw_of_cycle(5) == 2);
    CHECK(tw_of_complete(5) == 4);
    CHECK(tw_of_grid(3, 4) == 3);
    CHECK(tw_of_path(20) == 1);
    CHECK(tw_of_bipartite_complete(3, 5) == 3);
    PASS();

    TEST("treewidth_lower_bound");
    TWGraph* g = twg_create(5);
    twg_add_edge(g, 0, 1); twg_add_edge(g, 1, 2);
    twg_add_edge(g, 2, 3); twg_add_edge(g, 3, 4);
    CHECK(tw_lb_min_degree(g) >= 0);
    CHECK(tw_lb_max_clique(g) >= 0);
    twg_free(g);
    PASS();
}

/* L5: Upper bound heuristics */
void test_treewidth_upperbounds(void) {
    TEST("tw_ub_min_degree");
    TWGraph* g = twg_create_path(10);
    int ub = tw_ub_min_degree(g);
    CHECK(ub >= 0);
    twg_free(g);
    PASS();

    TEST("tw_ub_min_fill");
    g = twg_create_cycle(6);
    ub = tw_ub_min_fill(g);
    CHECK(ub >= 0);
    twg_free(g);
    PASS();

    TEST("tw_ub_mcs");
    g = twg_create_grid(2, 3);
    ub = tw_ub_mcs(g);
    CHECK(ub >= 0);
    twg_free(g);
    PASS();
}

/* L5: Exact treewidth for small graphs */
void test_treewidth_exact(void) {
    TEST("tw_exact_bruteforce_path");
    TWGraph* g = twg_create_path(5);
    int tw = tw_exact_bruteforce(g);
    CHECK(tw == 1);
    twg_free(g);
    PASS();

    TEST("tw_exact_bruteforce_cycle");
    g = twg_create_cycle(5);
    tw = tw_exact_bruteforce(g);
    CHECK(tw == 2);
    twg_free(g);
    PASS();
}

/* L5: DP on tree decomposition */
void test_dp_vertex_cover(void) {
    TEST("tw_dp_vertex_cover_path");
    TWGraph* g = twg_create_path(5);
    int tw = tw_exact_bruteforce(g);
    TreeDecomposition* td = tw_compute_decomposition(g, tw);
    CHECK(td != NULL);
    int vc = tw_dp_vertex_cover(g, td);
    CHECK(vc >= 0);
    td_free(td); twg_free(g);
    PASS();
}

/* L2: Graph generation utilities */
void test_graph_generation(void) {
    TEST("twg_create_tree");
    TWGraph* g = twg_create_tree(5);
    CHECK(g != NULL);
    CHECK(g->n == 5);
    twg_free(g);
    PASS();

    TEST("twg_create_grid");
    g = twg_create_grid(3, 3);
    CHECK(g != NULL);
    CHECK(g->n == 9);
    CHECK(twg_has_edge(g, 0, 1));
    CHECK(twg_has_edge(g, 0, 3));
    twg_free(g);
    PASS();

    TEST("twg_create_complete");
    g = twg_create_complete(4);
    CHECK(g != NULL);
    CHECK(g->m == 6);
    twg_free(g);
    PASS();
}

/* L2: Graph properties */
void test_graph_properties(void) {
    TEST("twg_is_connected");
    TWGraph* g = twg_create_path(5);
    CHECK(twg_is_connected(g));
    twg_free(g);
    PASS();

    TEST("twg_is_bipartite");
    g = twg_create_grid(3, 3);
    CHECK(twg_is_bipartite(g));
    twg_free(g);
    PASS();

    TEST("twg_is_chordal_complete");
    g = twg_create_complete(5);
    CHECK(twg_is_chordal(g));
    twg_free(g);
    PASS();
}

/* L1: Path decomposition */
void test_pathwidth(void) {
    TEST("pd_create");
    PathDecomposition* pd = pd_create();
    CHECK(pd != NULL);
    pd_free(pd);
    PASS();

    TEST("pd_to_td");
    TWGraph* g = twg_create_path(3);
    pd = pd_create();
    pd->n_vertices = 3;
    int bag1[] = {0, 1}; pd_add_node(pd, bag1, 2);
    int bag2[] = {1, 2}; pd_add_node(pd, bag2, 2);
    TreeDecomposition* td = pd_to_td(pd);
    CHECK(td != NULL);
    CHECK(td_get_width(td) >= 0);
    td_free(td); pd_free(pd); twg_free(g);
    PASS();
}

/* L5: Vertex separation number */
void test_vertex_separation(void) {
    TEST("vs_of_layout");
    TWGraph* g = twg_create_path(4);
    int layout[] = {0, 1, 2, 3};
    int vs = vs_of_layout(g, layout);
    CHECK(vs >= 0);
    twg_free(g);
    PASS();
}

/* L1: Information functions */
void test_print_info(void) {
    TEST("tw_print_info");
    tw_print_info();
    PASS();

    TEST("pw_print_info");
    pw_print_info();
    PASS();

    TEST("tw_dp_print_info");
    tw_dp_print_info();
    PASS();

    TEST("tw_graph_utils_print_info");
    tw_graph_utils_print_info();
    PASS();
}

/* L5: Nice tree decomposition */
void test_nice_td(void) {
    TEST("td_make_nice");
    TWGraph* g = twg_create_path(3);
    TreeDecomposition* td = td_create();
    int bag[] = {0, 1, 2};
    td->root = td_create_node(td, bag, 3, TD_LEAF);
    td->n_vertices = 3;
    TreeDecomposition* nice = td_make_nice(td);
    CHECK(nice != NULL);
    td_free(nice); td_free(td); twg_free(g);
    PASS();
}

/* L5: Best treewidth upper bound */
void test_treewidth_best_bound(void) {
    TEST("tw_lb_max_clique_path");
    TWGraph* g = twg_create_path(5);
    int mc = tw_lb_max_clique(g);
    CHECK(mc >= 0);
    twg_free(g);
    PASS();
}

/* L3: DP utilities */
void test_dp_utilities(void) {
    TEST("dp_table_create");
    int* table = dp_table_create(3, DP_MINIMIZE);
    CHECK(table != NULL);
    CHECK(table[0] == DP_INF);
    dp_table_free(table, 3);
    PASS();

    TEST("tw_mask_popcount");
    CHECK(tw_mask_popcount(0) == 0);
    CHECK(tw_mask_popcount(1) == 1);
    CHECK(tw_mask_popcount(7) == 3);
    CHECK(tw_mask_popcount(0xFF) == 8);
    PASS();
}

int main(void) {
    printf("=== mini-treewidth-pathwidth Test Suite ===\n\n");
    test_graph_create();
    test_td_create();
    test_treewidth_simple();
    test_treewidth_upperbounds();
    test_treewidth_exact();
    test_dp_vertex_cover();
    test_graph_generation();
    test_graph_properties();
    test_pathwidth();
    test_vertex_separation();
    test_print_info();
    test_nice_td();
    test_treewidth_best_bound();
    test_dp_utilities();
    printf("\n=== Results: %d/%d tests passed ===\n", tests_passed, tests_run);
    return tests_passed == tests_run ? 0 : 1;
}
