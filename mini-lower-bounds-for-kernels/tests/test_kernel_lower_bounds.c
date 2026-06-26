/*============================================================================
 * test_kernel_lower_bounds.c — Comprehensive test suite
 *
 * Tests every public API function across all modules.
 * Covers: L1 definitions, L2 core concepts, L3 mathematical structures,
 * L4 fundamental laws, L5 algorithms, L6 canonical problems.
 *
 * All tests use standard assert(). Run with: make test
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "parameterized_problem.h"
#include "or_composition.h"
#include "cross_composition.h"
#include "kernel_size_bound.h"
#include <assert.h>
#include <string.h>
#include <math.h>

static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) do { \
    tests_run++; \
    printf("  TEST %-50s ... ", name); \
} while(0)

#define PASS() do { \
    tests_passed++; \
    printf("PASSED\n"); \
} while(0)

/*===========================================================================
 * L1: KernelBound tests
 *===========================================================================*/

static void test_kb_create_free(void) {
    TEST("kb_create/kb_free lifecycle");
    KernelBound* b = kb_create("k-CLIQUE", 100, 10);
    assert(b != NULL);
    assert(strcmp(b->problem_name, "k-CLIQUE") == 0);
    assert(b->n == 100);
    assert(b->k == 10);
    assert(!b->has_polynomial_kernel);
    kb_free(b);
    PASS();
}

static void test_kb_set_evidence(void) {
    TEST("kb_set_evidence");
    KernelBound* b = kb_create("k-PATH", 50, 5);
    kb_set_evidence(b, "Bodlaender et al. 2009",
                    "NP not subset coNP/poly");
    assert(b->lower_bound_conditional == true);
    assert(strstr(b->evidence, "Bodlaender") != NULL);
    assert(strstr(b->implied_by, "coNP") != NULL);
    kb_free(b);
    PASS();
}

static void test_kb_null_safety(void) {
    TEST("kb_free/kb_print NULL safety");
    kb_free(NULL);
    kb_print(NULL);
    kb_set_evidence(NULL, NULL, NULL);
    assert(kb_is_poly_kernel_possible(NULL) == false);
    assert(kb_kernel_size_gap(NULL) == -1);
    PASS();
}

static void test_kb_kernel_size_gap(void) {
    TEST("kb_kernel_size_gap computation");
    KernelBound* b = kb_create("TEST", 100, 10);
    b->kernel_size_upper = 200;
    b->kernel_size_lower = 150;
    assert(kb_kernel_size_gap(b) == 50);
    b->kernel_size_lower = 0;
    assert(kb_kernel_size_gap(b) == -1);  /* incomplete */
    kb_free(b);
    PASS();
}

/*===========================================================================
 * L1: CompositionProof tests
 *===========================================================================*/

static void test_cp_create_verify(void) {
    TEST("CompositionProof create/verify");
    CompositionProof* cp = cp_create(COMPOSE_OR,
        "k-CLIQUE", "k-CLIQUE", 5);
    assert(cp != NULL);
    cp->input_parameter = 10;
    cp->output_parameter = 15;
    assert(cp_verify(cp));  /* param bound satisfied */
    cp->output_parameter = 10000;
    assert(!cp_verify(cp)); /* param bound violated */
    cp_free(cp);
    PASS();
}

static void test_cp_param_bound(void) {
    TEST("CompositionProof parameter bound");
    CompositionProof* cp = cp_create(COMPOSE_CROSS,
        "SAT", "k-DOMINATING SET", 100);
    cp->input_parameter = 20;
    cp->output_parameter = 30;
    cp->num_instances = 100;
    assert(cp_param_bound_satisfied(cp));
    cp_free(cp);
    PASS();
}

/*===========================================================================
 * L1: InstanceGroup tests
 *===========================================================================*/

static void test_ig_operations(void) {
    TEST("InstanceGroup create/add/query");
    InstanceGroup* g = ig_create(5);
    assert(g != NULL);
    assert(g->count == 5);

    ig_set_instance(g, 0, "x0", 10, true);
    ig_set_instance(g, 1, "x1", 20, false);
    ig_set_instance(g, 2, "x2", 30, true);
    ig_set_instance(g, 3, "x3", 40, false);
    ig_set_instance(g, 4, "x4", 50, true);

    assert(g->max_parameter == 50);
    assert(ig_any_yes(g) == true);
    assert(ig_all_yes(g) == false);
    assert(ig_count_yes(g) == 3);

    ig_set_instance(g, 1, "x1b", 20, true);
    assert(ig_count_yes(g) == 4);

    ig_free(g);
    PASS();
}

/*===========================================================================
 * L2: Lower bound queries
 *===========================================================================*/

static void test_kb_no_poly_kernel(void) {
    TEST("kb_no_polynomial_kernel known problems");
    assert(kb_no_polynomial_kernel("k-CLIQUE", 10) == true);
    assert(kb_no_polynomial_kernel("k-DOMINATING SET", 5) == true);
    assert(kb_no_polynomial_kernel("LONGEST PATH", 20) == true);
    assert(kb_no_polynomial_kernel("SET COVER", 15) == true);
    assert(kb_no_polynomial_kernel("k-STEINER TREE", 8) == true);
    assert(kb_no_polynomial_kernel("INDEPENDENT SET", 12) == true);
    assert(kb_no_polynomial_kernel("VERTEX COVER", 10) == false);
    PASS();
}

static void test_distillation_implies_collapse(void) {
    TEST("OR/AND distillation implies collapse");
    assert(kb_or_distillation_implies_collapse("CLIQUE") == true);
    assert(kb_or_distillation_implies_collapse("VERTEX-COVER") == true);
    assert(kb_or_distillation_implies_collapse("BOGUS") == false);
    assert(kb_and_distillation_implies_collapse("SAT") == true);
    assert(kb_and_distillation_implies_collapse("3SAT") == true);
    PASS();
}

/*===========================================================================
 * L4/L5: Composition methods
 *===========================================================================*/

static void test_kb_or_composition(void) {
    TEST("kb_or_composition valid instances");
    KernelBound* b1 = kb_create("k-CLIQUE", 50, 10);
    KernelBound* b2 = kb_create("k-CLIQUE", 60, 10);
    KernelBound* b3 = kb_create("k-CLIQUE", 70, 12);
    const KernelBound* instances[] = {b1, b2, b3};
    assert(kb_or_composition(instances, 3) == true);
    kb_free(b1); kb_free(b2); kb_free(b3);
    PASS();
}

static void test_kb_compose_disjoint_union(void) {
    TEST("kb_compose_disjoint_union");
    KernelBound* b1 = kb_create("k-CLIQUE", 30, 5);
    KernelBound* b2 = kb_create("k-CLIQUE", 40, 7);
    KernelBound* b3 = kb_create("k-CLIQUE", 50, 6);
    const KernelBound* instances[] = {b1, b2, b3};
    int out_param = 0;
    assert(kb_compose_disjoint_union(instances, 3, &out_param) == true);
    assert(out_param == 7);  /* max k_i */
    kb_free(b1); kb_free(b2); kb_free(b3);
    PASS();
}

static void test_kb_and_composition(void) {
    TEST("kb_and_composition NP-hard rejected");
    KernelBound* b1 = kb_create("k-CLIQUE", 30, 5);
    KernelBound* b2 = kb_create("k-CLIQUE", 40, 5);
    const KernelBound* instances[] = {b1, b2};
    /* AND composition is impossible for NP-hard problems */
    assert(kb_and_composition(instances, 2) == false);
    kb_free(b1); kb_free(b2);
    PASS();
}

/*===========================================================================
 * L1: ParameterizedProblem tests
 *===========================================================================*/

static void test_pp_create(void) {
    TEST("ParameterizedProblem create/print");
    ParameterizedProblem* p = pp_create("k-VERTEX-COVER");
    assert(p != NULL);
    assert(strcmp(p->name, "k-VERTEX-COVER") == 0);
    p->is_FPT = true;
    assert(pp_is_kernelizable(p) == true);
    p->is_FPT = false;
    assert(pp_is_kernelizable(p) == false);
    pp_free(p);
    PASS();
}

static void test_pp_W1_hard(void) {
    TEST("W[1]-hard prevents poly kernel");
    ParameterizedProblem* p = pp_create("k-CLIQUE");
    p->is_W1_hard = true;
    p->is_FPT = false;
    assert(w1_hard_prevents_poly_kernel(p) == true);
    p->is_FPT = true;
    assert(w1_hard_prevents_poly_kernel(p) == false);
    pp_free(p);
    PASS();
}

/*===========================================================================
 * L1: KernelResult tests
 *===========================================================================*/

static void test_kr_valid(void) {
    TEST("KernelResult validity");
    KernelResult* r = kr_create();
    r->kernel_n = 50;
    r->kernel_k = 10;
    r->reduction_ratio = 0.5;
    assert(kr_valid(r, 100) == true);
    assert(kr_valid(r, 5) == false);  /* kernel_k > original_k */
    kr_free(r);
    PASS();
}

/*===========================================================================
 * L2: FPTReduction tests
 *===========================================================================*/

static int dummy_transform(const char* x, int k, char** out_x, int* out_k) {
    (void)x; (void)k;
    *out_x = strdup("dummy");
    *out_k = 5;
    return 1;
}

static void test_fptr_apply(void) {
    TEST("FPTReduction apply");
    ParameterizedProblem* src = pp_create("A");
    ParameterizedProblem* tgt = pp_create("B");
    FPTReduction* r = fptr_create(src, tgt);
    r->transform = dummy_transform;

    char* out_x = NULL;
    int out_k = 0;
    assert(fptr_apply(r, "input", 10, &out_x, &out_k) == true);
    assert(strcmp(out_x, "dummy") == 0);
    assert(out_k == 5);
    free(out_x);

    fptr_free(r);
    pp_free(src);
    pp_free(tgt);
    PASS();
}

/*===========================================================================
 * L2: Distillation tests
 *===========================================================================*/

static void test_dist_polynomial(void) {
    TEST("Distillation polynomial check");
    Distillation* d = dist_create(10, 20, true);
    d->output_k = 25;
    assert(dist_is_polynomial(d) == true);  /* 25 <= (20+log(10)+1)^3 */
    d->output_k = 100000;
    assert(dist_is_polynomial(d) == false);  /* too large */
    dist_free(d);
    PASS();
}

/*===========================================================================
 * L5: OR-Composition tests
 *===========================================================================*/

static void test_orc_clique_disjoint_union(void) {
    TEST("ORC k-CLIQUE disjoint union");
    int out_n = 0, out_k = 0;
    orc_clique_disjoint_union(100, 5, 150, 5, &out_n, &out_k);
    assert(out_n == 250);   /* 100 + 150 */
    assert(out_k == 5);     /* max(5,5) */
    PASS();
}

static void test_orc_verify(void) {
    TEST("ORComposition verify");
    ORComposition* c = orc_create("k-CLIQUE", 10);
    c->or_property_holds = true;
    c->param_bound_holds = true;
    c->polytime_constructible = true;
    assert(orc_verify(c) == true);
    c->polytime_constructible = false;
    assert(orc_verify(c) == false);
    orc_free(c);
    PASS();
}

static void test_orc_bodlaender_yap(void) {
    TEST("Bodlaender-Yap condition");
    ORComposition* c = orc_create("k-CLIQUE", 5);
    c->max_input_k = 10;
    c->composed_k = 10;
    assert(orc_bodlaender_yap_condition(c) == true);
    c->composed_k = 100;
    assert(orc_bodlaender_yap_condition(c) == false);
    orc_free(c);
    PASS();
}

static void test_oris_operations(void) {
    TEST("ORInstanceSet add/count");
    ORInstanceSet* s = oris_create(4);
    assert(s != NULL);
    ORInstance* i1 = ori_create(0, 50, 10, true, "enc1");
    ORInstance* i2 = ori_create(1, 60, 20, false, "enc2");
    ORInstance* i3 = ori_create(2, 70, 15, true, "enc3");
    oris_add(s, i1);
    oris_add(s, i2);
    oris_add(s, i3);
    assert(s->max_k == 20);
    assert(oris_yes_count(s) == 2);
    assert(oris_has_yes(s) == true);
    oris_free(s);
    PASS();
}

/*===========================================================================
 * L5: Cross-Composition tests
 *===========================================================================*/

static void test_cc_clique_to_kclique(void) {
    TEST("CC CLIQUE -> k-CLIQUE");
    int out_n = 0, out_k = 0;
    cc_clique_to_kclique(50, 5, 3, &out_n, &out_k);
    assert(out_n == 150);  /* 50 * 3 */
    assert(out_k == 5);
    PASS();
}

static void test_uis_operations(void) {
    TEST("UnparamInstanceSet add/count");
    UnparamInstanceSet* s = uis_create(3);
    assert(s != NULL);
    UnparamInstance* u1 = ui_create(0, "SAT_enc1", 100, true);
    UnparamInstance* u2 = ui_create(1, "SAT_enc2", 120, false);
    UnparamInstance* u3 = ui_create(2, "SAT_enc3", 110, true);
    uis_add(s, u1);
    uis_add(s, u2);
    uis_add(s, u3);
    assert(s->max_size == 120);
    assert(uis_yes_count(s) == 2);
    assert(uis_has_yes(s) == true);
    uis_free(s);
    PASS();
}

static void test_fortnow_santhanam(void) {
    TEST("Fortnow-Santhanam barrier");
    /* NP-complete, 100 instances, size 50 -> compressed size 10 */
    assert(cc_fortnow_santhanam_violation(100, 50, 10, true) == true);
    /* Not NP-complete */
    assert(cc_fortnow_santhanam_violation(100, 50, 10, false) == false);
    /* Not a compression (compressed > poly(n,log t)) */
    assert(cc_fortnow_santhanam_violation(100, 50, 200000, true) == false);
    PASS();
}

/*===========================================================================
 * L5: Kernel Size Bound tests
 *===========================================================================*/

static void test_ksb_vertex_cover(void) {
    TEST("Vertex Cover 2k kernel bound");
    assert(ksb_vertex_cover_size(1000, 10) == 20);  /* 2k = 20 */
    assert(ksb_vertex_cover_size(15, 10) == 15);    /* n < 2k */
    assert(ksb_vertex_cover_size(100, 0) == 0);
    PASS();
}

static void test_ksb_fvs(void) {
    TEST("FVS O(k^2) kernel bound");
    assert(ksb_feedback_vertex_set_size(10000, 5) == 100);  /* 4*5^2 = 100 */
    assert(ksb_feedback_vertex_set_size(50, 5) == 50);      /* n < 4k^2 */
    PASS();
}

static void test_ksb_d_hitting_set(void) {
    TEST("d-Hitting Set O(k^{d-1}) bound");
    long d2 = ksb_d_hitting_set_size(100, 5, 2);
    assert(d2 == 10);  /* Vertex Cover case: 2k */
    long d3 = ksb_d_hitting_set_size(100, 5, 3);
    assert(d3 == 100); /* 4*5^2 = 100 */
    PASS();
}

static void test_ksb_has_poly_kernel(void) {
    TEST("ksb_has_poly_kernel query");
    char* ref = NULL;
    assert(ksb_has_poly_kernel("VERTEX COVER", &ref) == true);
    assert(strstr(ref, "Nemhauser") != NULL);
    free(ref);
    assert(ksb_has_poly_kernel("FEEDBACK VERTEX SET", NULL) == true);
    assert(ksb_has_poly_kernel("k-CLIQUE", NULL) == false);
    PASS();
}

static void test_ksd_database(void) {
    TEST("KernelSizeDatabase populate/lookup");
    KernelSizeDatabase* db = ksd_create();
    ksb_populate_known_bounds(db);
    assert(db->count >= 8);

    assert(ksd_count_poly_kernels(db) >= 5);
    assert(ksd_count_no_poly_kernels(db) >= 2);

    KernelSizeRecord* vc = ksd_lookup(db, "VERTEX COVER");
    assert(vc != NULL);
    assert(vc->upper_is_polynomial == true);
    assert(vc->upper_bound_size == 20);

    ksd_free(db);
    PASS();
}

/*===========================================================================
 * L8: SETH-based sparsification tests
 *===========================================================================*/

static void test_seth_barrier(void) {
    TEST("SETH sparsification barrier");
    double threshold = ksb_dcnf_sat_sparsification_bound(3);
    assert(threshold == 3.0);

    /* n=100 vars, compressed to 500 clauses, d=3:
     * n^3 = 1,000,000; n^{2.9} ~= 63,000
     * 500 < 63,000 -> violates SETH */
    assert(ksb_violates_seth_barrier(100, 500, 3) == true);

    /* compressed to 1,000,000 -> no violation */
    assert(ksb_violates_seth_barrier(100, 1000000, 3) == false);
    PASS();
}

static void test_kpath_seth(void) {
    TEST("k-PATH SETH lower bound");
    /* k=100, proposed kernel 50: 50 <= 100^{1.9} -> violates */
    assert(ksb_kpath_seth_lower_bound(100, 50) == true);
    /* proposed kernel 10000: > 100^{1.9} -> no violation */
    assert(ksb_kpath_seth_lower_bound(100, 10000) == false);
    PASS();
}

/*===========================================================================
 * L1: Standard parameterization tests
 *===========================================================================*/

static void test_par_functions(void) {
    TEST("Standard parameterization functions");
    assert(par_by_k("anything", 42) == 42);
    int lp = par_by_log_n("anything", 100);
    assert(lp == 7);  /* floor(log2(100)) + 1 = 6 + 1 = 7 */
    assert(par_by_log_n("anything", 1) == 1);
    assert(par_by_treewidth("g", 50) == 50);
    assert(par_by_solution_size("s", 30) == 30);
    PASS();
}

/*===========================================================================
 * L2: FPT queries
 *===========================================================================*/

static void test_fpt_brute_force(void) {
    TEST("fpt_brute_force_bound n^k");
    assert(fpt_brute_force_bound(5, 3) == 125);  /* 5^3 */
    assert(fpt_brute_force_bound(10, 0) == 1);
    assert(fpt_brute_force_bound(0, 5) == 0);
    assert(fpt_brute_force_bound(-1, 5) == 0);
    PASS();
}

/*===========================================================================
 * L5: Cross-composition SAT -> Dominating Set
 *===========================================================================*/

static void test_cc_sat_to_ds(void) {
    TEST("Cross-comp 3SAT -> DominatingSet");
    int gn = 0, kp = 0;
    int ret = cc_sat_to_dominating_set(10, 20, 5, &gn, &kp);
    assert(ret == 0);
    assert(gn > 0);
    assert(kp >= 11);  /* nvars + 1 + sqrt(log t) */
    PASS();
}

/*===========================================================================
 * L5: Compression theory
 *===========================================================================*/

static void test_compression_possible(void) {
    TEST("AND/OR compression feasibility");
    /* NP-complete: AND compression impossible */
    assert(ksb_and_compression_possible(10, 100, 50, "NP-complete") == false);
    assert(ksb_or_compression_possible(10, 100, 50, "NP-hard") == false);
    /* Non-NP: might be possible */
    assert(ksb_and_compression_possible(10, 100, 50, "P") == true);
    PASS();
}

/*===========================================================================
 * Main — run all tests
 *===========================================================================*/

int main(void) {
    printf("==========================================================\n");
    printf("KERNEL LOWER BOUNDS — Test Suite\n");
    printf("==========================================================\n\n");

    /* L1: Definitions */
    test_kb_create_free();
    test_kb_set_evidence();
    test_kb_null_safety();
    test_kb_kernel_size_gap();
    test_cp_create_verify();
    test_cp_param_bound();
    test_ig_operations();
    test_pp_create();
    test_kr_valid();
    test_par_functions();

    /* L2: Core Concepts */
    test_kb_no_poly_kernel();
    test_distillation_implies_collapse();
    test_pp_W1_hard();
    test_fptr_apply();
    test_dist_polynomial();
    test_fpt_brute_force();

    /* L4: Fundamental Laws + L5: Algorithms */
    test_kb_or_composition();
    test_kb_compose_disjoint_union();
    test_kb_and_composition();
    test_orc_clique_disjoint_union();
    test_orc_verify();
    test_orc_bodlaender_yap();
    test_oris_operations();
    test_cc_clique_to_kclique();
    test_uis_operations();
    test_fortnow_santhanam();
    test_cc_sat_to_ds();

    /* L5: Kernel Size Bounds */
    test_ksb_vertex_cover();
    test_ksb_fvs();
    test_ksb_d_hitting_set();
    test_ksb_has_poly_kernel();
    test_ksd_database();

    /* L8: SETH-based sparsification */
    test_seth_barrier();
    test_kpath_seth();

    /* L5: Compression theory */
    test_compression_possible();

    printf("\n==========================================================\n");
    printf("RESULTS: %d/%d tests passed\n", tests_passed, tests_run);
    printf("==========================================================\n");

    if (tests_passed == tests_run) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("SOME TESTS FAILED\n");
    return 1;
}
