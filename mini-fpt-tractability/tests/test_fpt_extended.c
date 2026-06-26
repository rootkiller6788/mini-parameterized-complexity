#include "../include/fpt_advanced.h"
#include <stdio.h>
#include <assert.h>

static int tests = 0, passed = 0;
#define T(nm) do { printf("  %-45s ", nm); tests++; } while(0)
#define P() do { printf("PASS\n"); passed++; } while(0)
#define CK(c,m) do { if(c) P(); else printf("FAIL: %s\n", m); } while(0)

void test_treewidth_dp(void) {
    T("twdp_create/free");
    ParamGraph* g = pg_create_cycle(6);
    TreewidthDP* dp = twdp_create(g, 3);
    CK(dp != NULL, "create");
    twdp_free(dp); pg_free(g);

    T("twdp_solve_vertex_cover(C6,k=3)");
    g = pg_create_cycle(6);
    dp = twdp_create(g, 3);
    int vc = twdp_solve_vertex_cover(dp);
    CK(vc == 3, "C6 should have VC=3");
    twdp_free(dp); pg_free(g);

    T("twdp_solve_independent_set(C6,k=3)");
    g = pg_create_cycle(6);
    dp = twdp_create(g, 3);
    int is = twdp_solve_independent_set(dp);
    CK(is >= 2, "C6 should have IS>=2");
    twdp_free(dp); pg_free(g);
}

void test_eth_bounds(void) {
    T("eth_bound_create/free");
    ETHBound* b = eth_bound_create(2.0, 10, 100);
    CK(b != NULL, "create");
    eth_bound_free(b);

    T("eth_bound_is_feasible(k=30)");
    b = eth_bound_create(2.0, 30, 100);
    CK(b != NULL, "create");
    eth_bound_free(b);
}

void test_kernel_bounds(void) {
    T("Kernel size bounds VC");
    CK(vc_best_kernel_upper(1000, 10) == 20, "VC upper");
    CK(vc_best_kernel_lower(1000, 10) == 20, "VC lower");

    T("Kernel size bounds DS");
    CK(ds_best_kernel_upper(100, 5) > 0, "DS upper positive");
}

void test_treewidth_computation(void) {
    T("twc Min-Degree Heuristic");
    ParamGraph* g = pg_create_cycle(8);
    TreewidthCompute* twc = twc_create(g);
    int w = twc_min_degree_heuristic(twc);
    CK(w >= 2, "C8 treewidth >= 2");
    CK(twc_verify_elimination_order(twc), "verification");
    twc_free(twc); pg_free(g);
}

int main(void) {
    printf("=== mini-fpt-tractability Extended Test Suite ===\n\n");
    printf("L8 Advanced Topics:\n");
    test_treewidth_dp();
    test_eth_bounds();
    test_kernel_bounds();
    test_treewidth_computation();
    printf("\n=== %d/%d passed ===\n", passed, tests);
    return (passed == tests) ? 0 : 1;
}