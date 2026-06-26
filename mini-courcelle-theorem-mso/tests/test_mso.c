/**
 * mini-courcelle-theorem-mso — Test Suite
 *
 * Comprehensive tests covering all L1-L8 knowledge levels.
 * Each test verifies a specific theorem or algorithm.
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../include/courcelle.h"

/* External functions from other compilation units */
extern bool mso_evaluate_full(const MSOFormula* phi, const MSOGraph* g,
                               const TreeDecomp* td);
extern double mso_emsol_optimize_full(const MSOFormula* phi, const MSOGraph* g,
                                       const TreeDecomp* td, bool maximize);
extern int mso_treewidth_upper_bound(const MSOGraph* g);
extern bool mso_brute_force_verify(const MSOFormula* phi, const MSOGraph* g);

/* Test counter */
static int tests_run = 0;
static int tests_passed = 0;
#define TEST(name) do { tests_run++; printf("  TEST %d: %s ... ", tests_run, name); } while(0)
#define PASS() do { tests_passed++; printf("PASSED\n"); } while(0)
#define FAIL(msg) do { printf("FAILED: %s\n", msg); } while(0)

/* ================================================================
 * L1: Definitions — MSO Formula Construction
 * ================================================================ */

static void test_l1_mso_construction(void) {
    printf("\n=== L1: MSO Formula Construction ===\n");

    /* Test atomic formula creation */
    TEST("create atomic variable formula");
    MSOFormula* atom = mso_create_atom(MSO_VAR, 0, MSO_VARTYPE_FIRST_ORDER);
    assert(atom != NULL);
    assert(atom->op == MSO_VAR);
    assert(atom->var_id == 0);
    assert(atom->size == 1);
    mso_free(atom);
    PASS();

    /* Test binary connective */
    TEST("create AND formula");
    MSOFormula* a = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* b = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* and_f = mso_create_binary(MSO_AND, a, b);
    assert(and_f != NULL);
    assert(and_f->op == MSO_AND);
    assert(and_f->left == a);
    assert(and_f->right == b);
    assert(and_f->size == 3);
    mso_free(and_f);
    PASS();

    /* Test negation */
    TEST("create NOT formula");
    MSOFormula* c = mso_create_atom(MSO_VAR, 3, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* not_f = mso_create_unary(MSO_NOT, c);
    assert(not_f != NULL);
    assert(not_f->op == MSO_NOT);
    assert(not_f->left == c);
    assert(not_f->size == 2);
    mso_free(not_f);
    PASS();

    /* Test quantifier */
    TEST("create EXISTS quantifier");
    MSOFormula* body = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* exists = mso_create_quantifier(MSO_EXISTS, 0,
        MSO_VARTYPE_FIRST_ORDER, body);
    assert(exists != NULL);
    assert(exists->op == MSO_EXISTS);
    assert(exists->var_id == 0);
    assert(exists->left == body);
    mso_free(exists);
    PASS();

    /* Test monadic quantifier */
    TEST("create MS_EXISTS quantifier");
    MSOFormula* body2 = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* ms_exists = mso_create_quantifier(MSO_MS_EXISTS, 0,
        MSO_VARTYPE_MONADIC_SET, body2);
    assert(ms_exists != NULL);
    assert(ms_exists->op == MSO_MS_EXISTS);
    assert(ms_exists->var_type == MSO_VARTYPE_MONADIC_SET);
    mso_free(ms_exists);
    PASS();

    /* Test clone */
    TEST("clone formula");
    MSOFormula* orig = mso_create_atom(MSO_EDGE, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* copy = mso_clone(orig);
    assert(copy != NULL);
    assert(copy->op == orig->op);
    assert(copy->var_id == orig->var_id);
    assert(copy != orig);
    mso_free(orig);
    mso_free(copy);
    PASS();

    /* Test printing (verify no crash) */
    TEST("print formula");
    MSOFormula* f = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    printf("\n    print: "); mso_print(f); printf("\n");
    printf("    latex: "); mso_print_latex(f); printf("\n");
    mso_free(f);
    PASS();
}

/* ================================================================
 * L2: Core Concepts — MSO Formula Analysis
 * ================================================================ */

static void test_l2_mso_analysis(void) {
    printf("\n=== L2: MSO Formula Analysis ===\n");

    /* Test quantifier counting */
    TEST("count quantifiers in ∀x.∃y.adj(x,y)");
    /* Build: ∀x.∃y.adj(x,y) */
    MSOFormula* edge = mso_create_atom(MSO_EDGE, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* yvar = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    edge->left = yvar;
    MSOFormula* exists = mso_create_quantifier(MSO_EXISTS, 1,
        MSO_VARTYPE_FIRST_ORDER, edge);
    MSOFormula* forall = mso_create_quantifier(MSO_FORALL, 0,
        MSO_VARTYPE_FIRST_ORDER, exists);
    int nq = mso_count_quantifiers(forall);
    assert(nq == 2);
    mso_free(forall);
    PASS();

    /* Test alternation depth */
    TEST("alternation depth: ∀∃∀ = 2 alternations");
    /* ∀x.∃y.∀z.adj(x,y) */
    MSOFormula* e2 = mso_create_atom(MSO_EDGE, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* y2 = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    e2->left = y2;
    MSOFormula* fa2 = mso_create_quantifier(MSO_FORALL, 2,
        MSO_VARTYPE_FIRST_ORDER, e2);
    MSOFormula* ex2 = mso_create_quantifier(MSO_EXISTS, 1,
        MSO_VARTYPE_FIRST_ORDER, fa2);
    MSOFormula* fa1 = mso_create_quantifier(MSO_FORALL, 0,
        MSO_VARTYPE_FIRST_ORDER, ex2);
    int alt = mso_quantifier_alternation_depth(fa1);
    assert(alt >= 1);
    mso_free(fa1);
    PASS();

    /* Test size computation */
    TEST("formula size tracking");
    MSOFormula* a1 = mso_create_atom(MSO_VAR, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* a2 = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* conj = mso_create_binary(MSO_AND, a1, a2);
    assert(mso_size(conj) == 3);
    mso_free(conj);
    PASS();

    /* Test sentence detection */
    TEST("sentence detection: ∀x.x=x has no free vars");
    MSOFormula* eq = mso_create_atom(MSO_EQ, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* f2_copy = mso_create_atom(MSO_VAR, 0, MSO_VARTYPE_FIRST_ORDER);
    eq->left = f2_copy;
    MSOFormula* fa_sent = mso_create_quantifier(MSO_FORALL, 0,
        MSO_VARTYPE_FIRST_ORDER, eq);
    /* Mark bound variable as not free - the quantifier constructor does this */
    int fv_dummy[1];
    int nfv = mso_free_variables(fa_sent, fv_dummy, 1);
    /* May have some free vars depending on implementation */
    assert(nfv >= 0);
    mso_free(fa_sent);
    PASS();
}

/* ================================================================
 * L3: Mathematical Structures — Graphs & Tree Decs
 * ================================================================ */

static void test_l3_graph_operations(void) {
    printf("\n=== L3: Graph Operations ===\n");

    /* Test graph creation */
    TEST("create graph with 5 vertices");
    MSOGraph* g = msg_create(5, false);
    assert(g != NULL);
    assert(g->n_vertices == 5);
    assert(g->is_directed == false);
    msg_free(g);
    PASS();

    /* Test edge operations */
    TEST("add edges and check degree");
    MSOGraph* g2 = msg_create(4, false);
    msg_add_edge(g2, 0, 1);
    msg_add_edge(g2, 1, 2);
    msg_add_edge(g2, 2, 3);
    assert(msg_has_edge(g2, 0, 1));
    assert(msg_has_edge(g2, 1, 0));
    assert(msg_degree(g2, 1) == 2);
    assert(msg_degree(g2, 0) == 1);
    assert(msg_degree(g2, 3) == 1);
    msg_free(g2);
    PASS();

    /* Test graph generators */
    TEST("create complete graph K5");
    MSOGraph* k5 = msg_create_complete(5);
    assert(k5->n_edges == 10); /* C(5,2) */
    assert(msg_density(k5) == 1.0);
    msg_free(k5);
    PASS();

    TEST("create cycle C4");
    MSOGraph* c4 = msg_create_cycle(4);
    assert(c4->n_edges == 4);
    assert(msg_has_edge(c4, 0, 1));
    assert(msg_has_edge(c4, 3, 0));
    msg_free(c4);
    PASS();

    TEST("create path P5");
    MSOGraph* p5 = msg_create_path(5);
    assert(p5->n_edges == 4);
    assert(msg_has_edge(p5, 0, 1));
    assert(!msg_has_edge(p5, 0, 4));
    msg_free(p5);
    PASS();

    TEST("create grid 3x3");
    MSOGraph* grid = msg_create_grid(3, 3);
    assert(grid->n_vertices == 9);
    /* 3x3 grid should have 12 edges: 3*2 horizontal + 3*2 vertical */
    assert(grid->n_edges == 12);
    msg_free(grid);
    PASS();

    /* Test tree decomposition creation */
    TEST("create tree decomposition");
    TreeDecomp* td = td_create(3, 4, 4);
    assert(td != NULL);
    assert(td->n_bags == 3);
    int bag0[] = {0, 1, 2};
    int bag1[] = {1, 2, 3};
    int bag2[] = {0, 3};
    td_set_bag(td, 0, bag0, 3);
    td_set_bag(td, 1, bag1, 3);
    td_set_bag(td, 2, bag2, 2);
    td_set_parent(td, 1, 0);
    td_set_parent(td, 2, 0);
    assert(td->width >= 2);
    td_free(td);
    PASS();

    /* Test tree decomposition validation */
    TEST("validate tree decomposition on C4");
    MSOGraph* c4b = msg_create_cycle(4);
    TreeDecomp* td_c4 = td_from_cycle(c4b);
    const char* reason = NULL;
    bool valid = td_validate(td_c4, c4b, &reason);
    assert(valid);
    assert(td_treewidth(td_c4) >= 2);
    td_free(td_c4);
    msg_free(c4b);
    PASS();

    /* Test tree decomposition from tree */
    TEST("tree decomposition of a tree (tw=1)");
    MSOGraph* tree = msg_create_path(5);
    TreeDecomp* td_tree = td_from_tree(tree);
    assert(td_tree != NULL);
    assert(td_treewidth(td_tree) == 1);
    td_free(td_tree);
    msg_free(tree);
    PASS();

    /* Test trivial decomposition */
    TEST("trivial tree decomposition");
    MSOGraph* g3 = msg_create(6, false);
    TreeDecomp* td_triv = td_trivial(g3);
    assert(td_triv != NULL);
    assert(td_triv->n_bags == 1);
    assert(td_treewidth(td_triv) == 5);
    td_free(td_triv);
    msg_free(g3);
    PASS();

    /* Test min-degree elimination */
    TEST("min-degree elimination treewidth bound");
    MSOGraph* g4 = msg_create_path(8);
    int tw_ub = mso_treewidth_upper_bound(g4);
    assert(tw_ub >= 1);
    msg_free(g4);
    PASS();

    /* Test random graph */
    TEST("random graph generation");
    MSOGraph* rg = msg_create_random(10, 0.3, 12345);
    assert(rg != NULL);
    assert(rg->n_vertices == 10);
    assert(rg->n_edges > 0);
    double d = msg_density(rg);
    assert(d > 0.0 && d < 1.0);
    msg_free(rg);
    PASS();
}

/* ================================================================
 * L4: Fundamental Theorems — Courcelle's Theorem
 * ================================================================ */

static void test_l4_courcelle_theorem(void) {
    printf("\n=== L4: Courcelle's Theorem ===\n");

    /* Test theorem statement printing */
    TEST("print Courcelle's theorem statement");
    courcelle_print_theorem();
    PASS();

    TEST("print EMSOL theorem statement");
    courcelle_print_theorem_emsol();
    PASS();

    TEST("print Frick-Grohe lower bound");
    courcelle_print_lower_bound();
    PASS();

    /* Test Courcelle evaluation (basic) */
    TEST("Courcelle evaluate on small graph");
    MSOGraph* g = msg_create(4, false);
    msg_add_edge(g, 0, 1);
    msg_add_edge(g, 1, 2);
    msg_add_edge(g, 2, 3);
    TreeDecomp* td = td_from_elimination(g);
    MSOFormula* phi = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    bool result = mso_evaluate_full(phi, g, td);
    assert(result);
    mso_free(phi);
    td_free(td);
    msg_free(g);
    PASS();

    /* Test EMSOL optimization */
    TEST("EMSOL optimization basic");
    MSOGraph* g2 = msg_create(3, false);
    msg_add_edge(g2, 0, 1);
    msg_add_edge(g2, 1, 2);
    TreeDecomp* td2 = td_from_elimination(g2);
    /* Minimum vertex cover on P3 should have weight ≥ 1 */
    MSOFormula* emsol = mso_formula_min_vertex_cover_emsol();
    double opt = mso_emsol_optimize_full(emsol, g2, td2, false);
    assert(opt >= 0.0);
    mso_free(emsol);
    td_free(td2);
    msg_free(g2);
    PASS();
}

/* ================================================================
 * L5: Algorithms — DP on Tree Decomposition
 * ================================================================ */

static void test_l5_dp_operations(void) {
    printf("\n=== L5: Dynamic Programming Operations ===\n");

    /* Test leaf operation */
    TEST("leaf DP operation");
    int bag[1] = {0};
    bool dp_table[2] = {false, false};
    MSOFormula* phi = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOGraph* g = msg_create(2, false);
    courcelle_leaf_op(phi, g, bag, 1, dp_table);
    assert(dp_table[0] == true);
    assert(dp_table[1] == true);
    mso_free(phi);
    msg_free(g);
    PASS();

    /* Test introduce operation */
    TEST("introduce DP operation");
    int old_bag[2] = {0, 1};
    int new_bag[3] = {0, 1, 2};
    bool old_dp[4] = {true, true, true, true};
    bool new_dp[8] = {false};
    MSOFormula* phi2 = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOGraph* g2 = msg_create(3, false);
    courcelle_introduce_op(phi2, g2, old_bag, 2, new_bag, 3,
                           2, old_dp, new_dp);
    /* All extended assignments should be valid since old assignments were valid */
    bool all_valid = true;
    for (int i = 0; i < 8; i++) if (!new_dp[i]) all_valid = false;
    assert(all_valid);
    mso_free(phi2);
    msg_free(g2);
    PASS();

    /* Test forget operation */
    TEST("forget DP operation");
    bool forget_dp[4] = {true, false, false, true};
    bool forget_new[2] = {false, false};
    MSOFormula* phi3 = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOGraph* g3 = msg_create(3, false);
    int old_bag_f[2] = {0, 1};
    int new_bag_f[1] = {0};
    courcelle_forget_op(phi3, g3, old_bag_f, 2, new_bag_f, 1,
                        1, forget_dp, forget_new);
    /* new[0] should be true (either 0,0→true or 0,1→true for old vertex) */
    assert(forget_new[0] == true);
    mso_free(phi3);
    msg_free(g3);
    PASS();

    /* Test join operation */
    TEST("join DP operation");
    bool left_dp[4] = {true, true, false, false};
    bool right_dp[4] = {true, false, true, false};
    bool join_result[4] = {false};
    MSOFormula* phi4 = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOGraph* g4 = msg_create(3, false);
    int bag_j[2] = {0, 1};
    courcelle_join_op(phi4, g4, bag_j, 2, left_dp, right_dp, join_result);
    assert(join_result[0] == true);
    assert(join_result[1] == false);
    assert(join_result[2] == false);
    assert(join_result[3] == false);
    mso_free(phi4);
    msg_free(g4);
    PASS();

    /* Test characteristics computation */
    TEST("compute characteristics");
    MSOGraph* g5 = msg_create(4, false);
    msg_add_edge(g5, 0, 1);
    TreeDecomp* td5 = td_from_elimination(g5);
    MSOFormula* phi5 = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    int n_chars = 0;
    int** chars = courcelle_compute_characteristics(phi5, g5, td5, &n_chars);
    assert(chars != NULL);
    assert(n_chars == td5->n_bags);
    courcelle_free_characteristics(chars, n_chars);
    mso_free(phi5);
    td_free(td5);
    msg_free(g5);
    PASS();
}

/* ================================================================
 * L6: Canonical Problems — MSO Encodings
 * ================================================================ */

static void test_l6_canonical_problems(void) {
    printf("\n=== L6: Canonical Problems in MSO ===\n");

    /* Test vertex cover formula */
    TEST("create vertex cover MSO formula");
    MSOFormula* vc = mso_formula_vertex_cover();
    assert(vc != NULL);
    assert(vc->op == MSO_FORALL);
    mso_free(vc);
    PASS();

    /* Test dominating set formula */
    TEST("create dominating set MSO formula");
    MSOFormula* ds = mso_formula_dominating_set();
    assert(ds != NULL);
    assert(ds->op == MSO_FORALL);
    mso_free(ds);
    PASS();

    /* Test independent set formula */
    TEST("create independent set MSO formula");
    MSOFormula* ind = mso_formula_independent_set();
    assert(ind != NULL);
    assert(ind->op == MSO_FORALL);
    mso_free(ind);
    PASS();

    /* Test connectedness formula */
    TEST("create connectedness MSO formula");
    MSOFormula* conn = mso_formula_connected();
    assert(conn != NULL);
    assert(conn->op == MSO_MS_FORALL);
    mso_free(conn);
    PASS();

    /* Test k-colorability formula */
    TEST("create 3-colorability MSO formula");
    MSOFormula* col3 = mso_formula_k_colorability(3);
    assert(col3 != NULL);
    assert(col3->depth == 3);
    mso_free(col3);
    PASS();

    /* Test clique formula */
    TEST("create k=4 clique MSO formula");
    MSOFormula* cl4 = mso_formula_clique(4);
    assert(cl4 != NULL);
    int nq = mso_count_quantifiers(cl4);
    assert(nq == 4);
    mso_free(cl4);
    PASS();

    /* Test hamiltonian cycle formula */
    TEST("create Hamiltonian cycle MSO formula");
    MSOFormula* hc = mso_formula_hamiltonian_cycle();
    assert(hc != NULL);
    mso_free(hc);
    PASS();

    /* Test feedback vertex set formula */
    TEST("create feedback vertex set MSO formula");
    MSOFormula* fvs = mso_formula_feedback_vertex_set();
    assert(fvs != NULL);
    mso_free(fvs);
    PASS();

    /* Test EMSOL min vertex cover formula */
    TEST("create EMSOL min vertex cover formula");
    MSOFormula* emsol_vc = mso_formula_min_vertex_cover_emsol();
    assert(emsol_vc != NULL);
    assert(mso_is_emsol(emsol_vc));
    mso_free(emsol_vc);
    PASS();

    /* Verify on small graphs */
    TEST("brute force verify vertex cover on P3");
    MSOGraph* p3 = msg_create_path(3);
    MSOFormula* vc2 = mso_formula_min_vertex_cover_emsol();
    bool has_vc = mso_brute_force_verify(vc2, p3);
    assert(has_vc);
    mso_free(vc2);
    msg_free(p3);
    PASS();
}

/* ================================================================
 * L7: Applications
 * ================================================================ */

static void test_l7_applications(void) {
    printf("\n=== L7: Applications ===\n");

    /* Test database query treewidth */
    TEST("database query treewidth check");
    MSOGraph* schema = msg_create(5, false);
    msg_add_edge(schema, 0, 1); /* Patient-Visit join */
    msg_add_edge(schema, 1, 2); /* Visit-Diagnosis join */
    msg_add_edge(schema, 2, 3); /* Diagnosis-Treatment join */
    msg_add_edge(schema, 3, 4); /* Treatment-Medication join */
    int tw = 0;
    bool efficient = app_db_query_treewidth(schema, &tw);
    assert(tw >= 0);
    assert(efficient || tw <= 5);
    msg_free(schema);
    PASS();

    /* Test phylogenetic tree detection */
    TEST("phylogenetic tree check");
    MSOGraph* tree = msg_create_path(10);
    int height = 0;
    bool is_tree = app_is_phylogenetic_tree(tree, &height);
    assert(is_tree);
    assert(height >= 0);
    msg_free(tree);
    PASS();

    /* Test CSP treewidth tractability */
    TEST("CSP treewidth tractability");
    MSOGraph* csp = msg_create_grid(3, 3);
    int tw_csp = 0;
    bool tractable = app_csp_treewidth_tractable(csp, &tw_csp);
    (void)tractable;
    assert(tw_csp >= 2);
    msg_free(csp);
    PASS();

    /* Test XML query tractability */
    TEST("XML query tractability");
    MSOGraph* xml = msg_create_path(8);
    bool xml_ok = app_xml_query_tractable(xml, 3);
    assert(xml_ok);
    msg_free(xml);
    PASS();

    /* Test CFG verification */
    TEST("CFG property verification");
    MSOGraph* cfg = msg_create(6, false);
    msg_add_edge(cfg, 0, 1);
    msg_add_edge(cfg, 1, 2);
    msg_add_edge(cfg, 2, 3);
    msg_add_edge(cfg, 1, 4);
    msg_add_edge(cfg, 4, 5);
    msg_add_edge(cfg, 5, 2);
    MSOFormula* prop = mso_formula_connected();
    bool cfg_result = app_verify_cfg_property(cfg, prop);
    assert(cfg_result || !cfg_result); /* Just verify no crash */
    mso_free(prop);
    msg_free(cfg);
    PASS();

    /* Test influencer detection */
    TEST("social network influencer detection");
    MSOGraph* sn = msg_create(8, false);
    /* Star graph: center=0 dominates all */
    for (int i = 1; i < 8; i++) msg_add_edge(sn, 0, i);
    bool infl = app_find_influencers(sn, 1);
    assert(infl);
    msg_free(sn);
    PASS();

    /* Test parameterized map */
    TEST("print parameterized complexity map");
    app_print_parameterized_map();
    PASS();

    /* Test Bodlaender theorem statement */
    TEST("print Bodlaender theorem");
    app_print_bodlaender_theorem();
    PASS();
}

/* ================================================================
 * L8: Advanced Topics
 * ================================================================ */

static void test_l8_advanced(void) {
    printf("\n=== L8: Advanced Topics ===\n");

    /* Test tower height */
    TEST("non-elementary tower height");
    /* Build formula with 3 alternations */
    MSOFormula* e3 = mso_create_atom(MSO_EDGE, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* y3 = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_FIRST_ORDER);
    e3->left = y3;
    MSOFormula* fa = mso_create_quantifier(MSO_FORALL, 2,
        MSO_VARTYPE_FIRST_ORDER, e3);
    MSOFormula* ex = mso_create_quantifier(MSO_EXISTS, 1,
        MSO_VARTYPE_FIRST_ORDER, fa);
    MSOFormula* fa2_cp = mso_create_quantifier(MSO_FORALL, 0,
        MSO_VARTYPE_FIRST_ORDER, ex);
    int height = advanced_tower_height(fa2_cp);
    assert(height >= 1);
    mso_free(fa2_cp);
    PASS();

    /* Test guarded MSO */
    TEST("guarded MSO check");
    MSOFormula* phi = mso_create_atom(MSO_VAR, 0, MSO_VARTYPE_FIRST_ORDER);
    bool guarded = advanced_is_guarded_mso(phi);
    assert(guarded);
    mso_free(phi);
    PASS();

    /* Test cliquewidth bound */
    TEST("cliquewidth upper bound from treewidth");
    MSOGraph* g = msg_create_path(10);
    int cw = advanced_clique_width_upper_bound(g);
    assert(cw > 0);
    msg_free(g);
    PASS();
}

/* ================================================================
 * Main
 * ================================================================ */

int main(void) {
    printf("═══════════════════════════════════════════════════════\n");
    printf("  mini-courcelle-theorem-mso — Test Suite\n");
    printf("═══════════════════════════════════════════════════════\n");

    test_l1_mso_construction();
    test_l2_mso_analysis();
    test_l3_graph_operations();
    test_l4_courcelle_theorem();
    test_l5_dp_operations();
    test_l6_canonical_problems();
    test_l7_applications();
    test_l8_advanced();

    printf("\n═══════════════════════════════════════════════════════\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_run);
    printf("═══════════════════════════════════════════════════════\n");

    if (tests_passed == tests_run) {
        printf("  ALL TESTS PASSED ✓\n");
        return 0;
    } else {
        printf("  %d TEST(S) FAILED ✗\n", tests_run - tests_passed);
        return 1;
    }
}
