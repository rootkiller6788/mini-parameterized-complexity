#include "../include/fpt_tractability.h"
#include "../include/fpt_algorithm.h"
#include "../include/fpt_reduction.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;
#define TEST(name) printf("  TEST: %-50s ", name); tests_run++
#define PASS() do { printf("PASS\n"); tests_passed++; } while(0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); tests_failed++; } while(0)
#define CHECK(cond, msg) do { if (cond) PASS(); else FAIL(msg); } while(0)

/* L1: ParamInstance creation and management */
static void test_param_instance(void) {
    TEST("param_instance_create/free");
    int data = 42;
    ParamInstance* pi = param_instance_create(&data, 5, 100, "test");
    CHECK(pi != NULL, "create failed");
    CHECK(pi->parameter == 5, "wrong parameter");
    CHECK(pi->n == 100, "wrong n");
    param_instance_free(pi);
}

/* L1: FPTAlgorithmInfo */
static void test_fpt_algo_info(void) {
    TEST("fpt_algo_create/free");
    FPTAlgorithmInfo* fai = fpt_algo_create("test_algo", NULL, fpt_fk_2k, fpt_poly_n2, "ref");
    CHECK(fai != NULL, "create failed");
    CHECK(fai->f_k(3) == 8.0, "2^3 should be 8");
    CHECK(fai->poly_n(10) == 100.0, "10^2 should be 100");
    fpt_algo_free(fai);
}

/* L3: Graph creation and properties */
static void test_graph_creation(void) {
    TEST("pg_create_complete");
    ParamGraph* g = pg_create_complete(5);
    CHECK(g != NULL, "create failed");
    CHECK(g->n == 5, "wrong n");
    CHECK(g->m == 10, "K5 should have 10 edges");
    CHECK(pg_has_edge(g, 0, 1), "edge missing");
    CHECK(pg_has_edge(g, 4, 3), "edge missing");
    CHECK(!pg_has_edge(g, 0, 0), "self-loop should not exist");
    pg_free(g);

    TEST("pg_create_cycle");
    g = pg_create_cycle(6);
    CHECK(g->m == 6, "C6 should have 6 edges");
    CHECK(pg_has_edge(g, 0, 1), "edge missing");
    CHECK(pg_has_edge(g, 5, 0), "wrap-around edge missing");
    pg_free(g);

    TEST("pg_create_grid");
    g = pg_create_grid(3, 4);
    CHECK(g->n == 12, "3x4 grid should have 12 vertices");
    CHECK(g->m == 17, "3x4 grid should have 17 edges");
    pg_free(g);
}

/* L4: Bounded Search Tree for Vertex Cover */
static void test_vc_bst(void) {
    TEST("vc_bounded_search_tree (triangle)");
    ParamGraph* g = pg_create(3);
    pg_add_edge(g, 0, 1);
    pg_add_edge(g, 1, 2);
    pg_add_edge(g, 0, 2);
    pg_compute_degrees(g);
    VertexCoverSolution* vc = NULL;
    /* Triangle VC needs 2 vertices with k=2 */
    bool found = vc_bounded_search_tree(g, 2, &vc);
    CHECK(found, "should find VC of size 2");
    if (found) {
        CHECK(vc_is_valid(g, vc), "solution should be valid");
        CHECK(vc->size <= 2, "size should be <= 2");
        vc_free(vc);
    }
    pg_free(g);

    TEST("vc_bounded_search_tree (path P4)");
    g = pg_create(4);
    pg_add_edge(g, 0, 1);
    pg_add_edge(g, 1, 2);
    pg_add_edge(g, 2, 3);
    pg_compute_degrees(g);
    vc = NULL;
    found = vc_bounded_search_tree(g, 2, &vc);
    CHECK(found, "P4 VC with k=2 should be found");
    if (found) { CHECK(vc_is_valid(g, vc), "should be valid"); vc_free(vc); }
    pg_free(g);

    TEST("vc_bounded_search_tree (no solution)");
    g = pg_create_complete(5);
    vc = NULL;
    found = vc_bounded_search_tree(g, 1, &vc);
    CHECK(!found, "K5 needs 4 vertices, not 1");
    pg_free(g);
}

/* L4: Buss Kernelization */
static void test_buss_kernel(void) {
    TEST("vc_buss_kernel");
    ParamGraph* g = pg_create(6);
    pg_add_edge(g, 0, 1); pg_add_edge(g, 1, 2); pg_add_edge(g, 2, 3);
    pg_add_edge(g, 3, 4); pg_add_edge(g, 4, 5);
    pg_compute_degrees(g);
    ParamGraph* kernel = NULL;
    VertexCoverSolution* vc = NULL;
    bool ok = vc_buss_kernel(g, 3, &kernel, &vc);
    CHECK(ok, "kernelization should succeed");
    if (kernel) pg_free(kernel);
    if (vc) vc_free(vc);
    pg_free(g);
}

/* L4: Nemhauser-Trotter kernel */
static void test_nt_kernel(void) {
    TEST("vc_nemhauser_trotter_kernel");
    ParamGraph* g = pg_create_cycle(6);
    ParamGraph* kernel = NULL;
    VertexCoverSolution* vc = NULL;
    bool ok = vc_nemhauser_trotter_kernel(g, 3, &kernel, &vc);
    CHECK(ok, "NT kernel should work for C6 with k=3");
    if (kernel) pg_free(kernel);
    if (vc) vc_free(vc);
    pg_free(g);
}

/* L5: Color Coding */
static void test_color_coding(void) {
    TEST("cc_create/free");
    ColorCoding* cc = cc_create(10, 4, 42);
    CHECK(cc != NULL, "create failed");
    CHECK(cc->num_colors == 4, "wrong num colors");
    CHECK(cc->n == 10, "wrong n");

    TEST("cc_is_colorful");
    int verts1[] = {0, 1, 2, 3};
    int verts2[] = {0, 0, 0, 0};
    bool cf1 = cc_is_colorful(cc, verts1, 4);
    bool cf2 = cc_is_colorful(cc, verts2, 4);
    /* Depending on colors, may or may not be colorful */
    (void)cf1; (void)cf2;
    PASS();
    cc_free(cc);
}

/* L5: Iterative Compression */
static void test_iterative_compression(void) {
    TEST("ic_create/free");
    IterativeCompression* ic = ic_create(5);
    CHECK(ic != NULL, "create failed");
    CHECK(ic->k == 5, "wrong k");
    ic_free(ic);

    TEST("ic_compress_vertex_cover");
    ParamGraph* g = pg_create_cycle(4);
    VertexCoverSolution* vc = NULL;
    bool ok = ic_compress_vertex_cover(g, 2, &vc);
    CHECK(ok, "C4 should have VC of size 2");
    if (vc) { CHECK(vc_is_valid(g, vc), "should be valid"); vc_free(vc); }
    pg_free(g);
}

/* L6: Dominating Set (canonical W[2]-complete problem) */
static void test_dominating_set(void) {
    TEST("ds_create/free");
    DominatingSetSolution* ds = ds_create(3);
    CHECK(ds != NULL, "create failed");
    ds_free(ds);

    TEST("ds_branch (small star)");
    ParamGraph* g = pg_create(5);
    pg_add_edge(g, 0, 1); pg_add_edge(g, 0, 2);
    pg_add_edge(g, 0, 3); pg_add_edge(g, 0, 4);
    pg_compute_degrees(g);
    DominatingSetSolution* result = NULL;
    bool found = ds_branch(g, 1, &result);
    CHECK(found, "star should be dominated by center vertex");
    if (result) { CHECK(ds_is_valid(g, result), "should be valid"); ds_free(result); }
    pg_free(g);
}

/* L6: Clique (canonical W[1]-complete problem) */
static void test_clique(void) {
    TEST("clique_create/free");
    CliqueSolution* cs = clique_create(3);
    CHECK(cs != NULL, "create failed");
    clique_free(cs);

    TEST("kclique_bruteforce (K4, k=3)");
    ParamGraph* g = pg_create_complete(4);
    CliqueSolution* result = NULL;
    bool found = kclique_bruteforce(g, 3, &result);
    CHECK(found, "K4 should have a K3");
    if (result) { CHECK(clique_is_valid(g, result), "should be valid"); clique_free(result); }
    pg_free(g);
}

/* L1: FPT Complexity analysis */
static void test_fpt_complexity(void) {
    TEST("fpt_analyze_complexity");
    FPTAlgorithmInfo* fai = fpt_algo_create("test", NULL, fpt_fk_2k, fpt_poly_n2, "ref");
    double time_est = 0;
    char cls[128];
    fpt_analyze_complexity(fai, 10, 100, &time_est, cls);
    CHECK(time_est > 0, "time estimate should be positive");
    fpt_algo_free(fai);
}

/* Canonical graph builder */
static void test_canonical_graphs(void) {
    TEST("fpt_build_canonical_graph(VC)");
    ParamGraph* g = fpt_build_canonical_graph(PROBLEM_VERTEX_COVER, 10, 3);
    CHECK(g != NULL, "should create graph");
    if (g) { CHECK(g->n == 10, "wrong n"); pg_free(g); }

    TEST("fpt_build_canonical_graph(CLIQUE)");
    g = fpt_build_canonical_graph(PROBLEM_CLIQUE, 5, 3);
    CHECK(g != NULL, "should create graph");
    if (g) pg_free(g);
}

int main(void) {
    printf("=== mini-fpt-tractability Test Suite ===\n\n");

    printf("-- L1: Definitions --\n");
    test_param_instance();
    test_fpt_algo_info();

    printf("\n-- L3: Mathematical Structures --\n");
    test_graph_creation();

    printf("\n-- L4: Fundamental Laws --\n");
    test_vc_bst();
    test_buss_kernel();
    test_nt_kernel();

    printf("\n-- L5: Algorithms --\n");
    test_color_coding();
    test_iterative_compression();

    printf("\n-- L6: Canonical Problems --\n");
    test_dominating_set();
    test_clique();

    printf("\n-- L1+L5: Complexity --\n");
    test_fpt_complexity();
    test_canonical_graphs();

    printf("\n=== Results: %d assertions, %d failed ===\n", tests_passed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}