#include "kernelization.h"
#include "kernel_graph.h"
#include "crown_reduction.h"
#include "sunflower_kernel.h"
#include "kernel_size_bounds.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) printf("  TEST: %s ... ", name)
#define PASS() do { printf("PASS\n"); tests_passed++; } while(0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); tests_failed++; } while(0)
#define CHECK(cond, msg) do { if (cond) PASS(); else FAIL(msg); } while(0)

/* ---- L1: Graph Construction ---- */
static void test_graph_create(void) {
    TEST("Graph create/destroy");
    KernelGraph* g = kg_create(10);
    CHECK(g != NULL, "kg_create(10) returned NULL");
    CHECK(g->n == 10, "n should be 10");
    CHECK(g->m == 0, "m should be 0 initially");
    kg_free(g);
}

static void test_graph_add_edges(void) {
    TEST("Graph add edges");
    KernelGraph* g = kg_create(5);
    kg_add_edge(g, 0, 1); kg_add_edge(g, 0, 2);
    kg_add_edge(g, 1, 2); kg_add_edge(g, 1, 3);
    kg_add_edge(g, 2, 4);
    CHECK(g->m == 5, "should have 5 edges");
    CHECK(g->adj[0][1] == 1, "edge 0-1 should exist");
    CHECK(g->degrees[1] == 3, "vertex 1 should have degree 3");
    kg_free(g);
}

static void test_graph_remove_vertex(void) {
    TEST("Graph remove vertex");
    KernelGraph* g = kg_create(4);
    kg_add_edge(g, 0, 1); kg_add_edge(g, 0, 2);
    kg_add_edge(g, 1, 3);
    kg_remove_vertex(g, 1);
    CHECK(!g->active[1], "vertex 1 should be inactive");
    CHECK(g->adj[0][1] == 0, "edge 0-1 removed");
    kg_free(g);
}

static void test_high_degree_rule(void) {
    TEST("High-degree reduction rule");
    KernelGraph* g = kg_create(4);
    /* Star: center 0 connected to 1,2,3. deg(0)=3 */
    kg_add_edge(g, 0, 1); kg_add_edge(g, 0, 2); kg_add_edge(g, 0, 3);
    int k = 2;
    /* deg(0)=3 > k=2, so take 0. k'=1. Remaining isolated vertices removed.
       No edges left, YES instance. */
    KernelGraph* kernel = NULL; int kernel_k = 0;
    bool ok = kernel_buss_vertex_cover(g, k, &kernel, &kernel_k);
    CHECK(ok, "star with center deg=3 > k=2: take center, k'=1, YES");
    if (ok) CHECK(kernel_k == 1, "kernel k should be 1 after taking center");
    kg_free(g); if (kernel) kg_free(kernel);
}

static void test_trivial_yes(void) {
    TEST("Trivial YES instance");
    KernelGraph* g = kg_create(3);
    int k = 0;
    KernelGraph* kernel = NULL; int kernel_k = 0;
    bool ok = kernel_buss_vertex_cover(g, k, &kernel, &kernel_k);
    CHECK(ok, "empty graph with k=0 should be YES");
    kg_free(g); if (kernel) kg_free(kernel);
}

static void test_buss_bound(void) {
    TEST("Buss kernel size bound");
    CHECK(kernel_size_bound_buss(10) == 110, "Buss: k^2+k=110");
    CHECK(kernel_size_bound_nt(10) == 20, "NT: 2k=20");
    CHECK(kernel_size_bound_crown(10) == 30, "Crown: 3k=30");
}

static void test_ke(void) {
    TEST("Kernel equivalence");
    long long f(int k) { long long r=1; for(int i=0;i<k;i++)r*=2; return r; }
    KernelEquivalence* ke = ke_analyze_fpt(f, 5, 100);
    CHECK(ke != NULL && ke->kernel_exists, "FPT implies kernel exists");
    ke_free(ke);
}

static void test_nt(void) {
    TEST("Nemhauser-Trotter kernel");
    KernelGraph* g = kg_create(5);
    kg_add_edge(g,0,1); kg_add_edge(g,1,2);
    kg_add_edge(g,2,3); kg_add_edge(g,3,4);
    KernelGraph* kernel = NULL; int k=3, kk=0;
    bool ok = kernel_nemhauser_trotter(g, k, &kernel, &kk);
    CHECK(ok, "NT should succeed for path with k=3");
    if (kernel) kg_free(kernel);
    kg_free(g);
}

static void test_hg(void) {
    TEST("Hypergraph create");
    Hypergraph* hg = hg_create(10, 20, 3);
    CHECK(hg != NULL, "hg_create returns non-NULL");
    int e1[] = {0,1,2};
    CHECK(hg_add_edge(hg, e1, 3) == 0, "first edge index 0");
    CHECK(hg->num_edges == 1, "one edge");
    hg_free(hg);
}

static void test_sunflower_detect(void) {
    TEST("Sunflower detection");
    Hypergraph* hg = hg_create_example_3hs(1);
    CHECK(hg && hg->num_edges == 4, "4 edges");
    Sunflower* sf = sunflower_find_greedy(hg, 2);
    CHECK(sf && sf->found && sf->core_size > 0, "sunflower found");
    if (sf) {
        for (int i=0; i<sf->num_petals; i++) free(sf->petals[i]);
        free(sf->petals); free(sf->core); free(sf);
    }
    hg_free(hg);
}

static void test_sf_bound(void) {
    TEST("Sunflower size bound");
    CHECK(sunflower_size_bound(3,3) == 384, "4!*2^4=384");
}

static void test_lb(void) {
    TEST("Kernel lower bounds");
    CHECK(kernel_lb_path_no_poly_kernel(), "k-PATH no poly kernel");
    CHECK(kernel_lb_dominating_set_general(), "DS no poly kernel");
}

static void test_meta(void) {
    TEST("Meta-kernelization");
    MetaKernel* mk = mk_create("MSO", 10);
    CHECK(mk && mk_applicable_to(mk, "VERTEX-COVER"), "applies to VC");
    CHECK(mk && mk_applicable_to(mk, "DOMINATING-SET"), "applies to DS");
    mk_free(mk);
}

static void test_crown(void) {
    TEST("Crown decomposition");
    KernelGraph* g = kg_create(6);
    kg_add_edge(g,0,2); kg_add_edge(g,1,3);
    kg_add_edge(g,0,4); kg_add_edge(g,1,4);
    kg_add_edge(g,2,5); kg_add_edge(g,3,5);
    kg_compute_degrees(g);
    CrownDecomposition* cd = NULL;
    bool found = crown_find_via_lp(g, &cd);
    if (found && cd) { CHECK(cd->is_valid, "valid crown"); crown_free(cd); }
    kg_free(g);
}

static void test_bg_match(void) {
    TEST("Bipartite matching");
    BipartiteGraph* bg = bg_create(3,3);
    bg_add_edge(bg,0,0); bg_add_edge(bg,0,1);
    bg_add_edge(bg,1,1); bg_add_edge(bg,2,2);
    int ml[3], mr[3];
    CHECK(bg_max_matching(bg,ml,mr) == 3, "matching size 3");
    bg_free(bg);
}

int main(void) {
    printf("=== Kernelization Theory Test Suite ===\n\n");
    printf("L1 Definitions:\n");
    test_graph_create(); test_graph_add_edges(); test_graph_remove_vertex();
    printf("\nL2 Core Concepts:\n");
    test_high_degree_rule(); test_trivial_yes(); test_meta();
    printf("\nL3 Math Structures:\n");
    test_bg_match();
    printf("\nL4 Fundamental Laws:\n");
    test_buss_bound(); test_ke(); test_sf_bound();
    printf("\nL5 Algorithms:\n");
    test_nt(); test_crown();
    printf("\nL6 Canonical Problems:\n");
    test_hg(); test_sunflower_detect();
    printf("\nL8 Advanced Topics:\n");
    test_lb();
    printf("\n=== Results: %d passed, %d failed ===\n",
           tests_passed, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
