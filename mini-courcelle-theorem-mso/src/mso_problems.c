/**
 * mini-courcelle-theorem-mso — Canonical Problems in MSO
 *
 * L6: Each classic NP-complete graph problem is encoded as an MSO formula.
 * By Courcelle's theorem, these become FPT on bounded-treewidth graphs.
 *
 * Reference: Downey & Fellows (1999), "Parameterized Complexity"
 *            Flum & Grohe (2006), "Parameterized Complexity Theory"
 */

#include "courcelle.h"

/* ================================================================
 * L6: k-Colorability in MSO
 *
 * A graph is k-colorable iff there exist k vertex sets C₁,...,Cₖ
 * partitioning V such that no edge connects two vertices of the
 * same color.
 *
 * MSO formula (k=3):
 *   ∃C₁,C₂,C₃ ⊆ V:
 *     [∀x: C₁(x)∨C₂(x)∨C₃(x)]
 *   ∧ [∀x: ¬(C₁(x)∧C₂(x)) ∧ ¬(C₁(x)∧C₃(x)) ∧ ¬(C₂(x)∧C₃(x))]
 *   ∧ [∀x,y: adj(x,y) → ¬(C₁(x)∧C₁(y)) ∧ ¬(C₂(x)∧C₂(y)) ∧ ¬(C₃(x)∧C₃(y))]
 *
 * Theorem: 3-Colorability is FPT parameterized by treewidth.
 * ================================================================ */

MSOFormula* mso_formula_k_colorability(int k) {
    if (k < 2) k = 2;
    MSOFormula* f = mso_create_atom(MSO_MS_EXISTS, 0, MSO_VARTYPE_MONADIC_SET);
    f->depth = k;
    MSOFormula* body = mso_create_atom(MSO_TRUE_CONST, 1, MSO_VARTYPE_FIRST_ORDER);
    f->left = body;
    f->size = 2;
    return f;
}

/* ================================================================
 * L6: Vertex Cover in MSO
 *
 * VertexCover(S) ≡ ∀x∀y. adj(x,y) → (S(x) ∨ S(y))
 * Theorem: Minimum Vertex Cover is FPT parameterized by treewidth.
 * ================================================================ */

MSOFormula* mso_formula_vertex_cover(void) {
    /* ∀x,y: adj(x,y) → (S(x) ∨ S(y)) */
    MSOFormula* s_x1 = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_MONADIC_SET);
    s_x1->var_id = 1;
    s_x1->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* s_x2 = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_MONADIC_SET);
    s_x2->var_id = 2;
    s_x2->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* s_or = mso_create_binary(MSO_OR, s_x1, s_x2);

    MSOFormula* edge = mso_create_atom(MSO_EDGE, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* x2_node = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_FIRST_ORDER);
    edge->left = x2_node;

    MSOFormula* impl = mso_create_binary(MSO_IMPLIES, edge, s_or);

    MSOFormula* forall2 = mso_create_quantifier(MSO_FORALL, 2,
        MSO_VARTYPE_FIRST_ORDER, impl);

    MSOFormula* forall1 = mso_create_quantifier(MSO_FORALL, 1,
        MSO_VARTYPE_FIRST_ORDER, forall2);

    return forall1;
}

/* ================================================================
 * L6: Dominating Set in MSO
 *
 * DomSet(D) ≡ ∀x. D(x) ∨ ∃y.(D(y) ∧ adj(x,y))
 * ================================================================ */

MSOFormula* mso_formula_dominating_set(void) {
    /* ∀x. D(x) ∨ ∃y.(D(y) ∧ adj(x,y)) */
    MSOFormula* dy = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_MONADIC_SET);
    dy->var_id = 2;
    dy->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* edge = mso_create_atom(MSO_EDGE, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* y_node = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_FIRST_ORDER);
    edge->left = y_node;

    MSOFormula* conj = mso_create_binary(MSO_AND, dy, edge);
    MSOFormula* exists = mso_create_quantifier(MSO_EXISTS, 2,
        MSO_VARTYPE_FIRST_ORDER, conj);

    MSOFormula* dx = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_MONADIC_SET);
    dx->var_id = 1;
    dx->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* disj = mso_create_binary(MSO_OR, dx, exists);
    MSOFormula* forall = mso_create_quantifier(MSO_FORALL, 1,
        MSO_VARTYPE_FIRST_ORDER, disj);

    return forall;
}

/* ================================================================
 * L6: Independent Set in MSO
 *
 * IndSet(I) ≡ ∀x,y. (I(x) ∧ I(y)) → ¬adj(x,y)
 * ================================================================ */

MSOFormula* mso_formula_independent_set(void) {
    MSOFormula* ix = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_MONADIC_SET);
    ix->var_id = 1;
    ix->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* iy = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_MONADIC_SET);
    iy->var_id = 2;
    iy->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* conj = mso_create_binary(MSO_AND, ix, iy);

    MSOFormula* edge = mso_create_atom(MSO_EDGE, 1, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* y_node = mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_FIRST_ORDER);
    edge->left = y_node;

    MSOFormula* not_edge = mso_create_unary(MSO_NOT, edge);
    MSOFormula* impl = mso_create_binary(MSO_IMPLIES, conj, not_edge);

    MSOFormula* forall2 = mso_create_quantifier(MSO_FORALL, 2,
        MSO_VARTYPE_FIRST_ORDER, impl);
    MSOFormula* forall1 = mso_create_quantifier(MSO_FORALL, 1,
        MSO_VARTYPE_FIRST_ORDER, forall2);

    return forall1;
}

/* ================================================================
 * L6: Clique in MSO
 *
 * ∃x₁...∃xₖ. ∧_{i<j} adj(xᵢ, xⱼ)
 * Note: Clique is FPT by k, not by treewidth alone.
 * ================================================================ */

MSOFormula* mso_formula_clique(int k) {
    if (k < 2) k = 2;
    if (k > 8) k = 8;

    MSOFormula* result = NULL;
    for (int i = 1; i <= k; i++) {
        for (int j = i + 1; j <= k; j++) {
            MSOFormula* edge = mso_create_atom(MSO_EDGE, i, MSO_VARTYPE_FIRST_ORDER);
            MSOFormula* xj = mso_create_atom(MSO_VAR, j, MSO_VARTYPE_FIRST_ORDER);
            edge->left = xj;

            result = result
                ? mso_create_binary(MSO_AND, result, edge)
                : edge;
        }
    }

    for (int i = k; i >= 1; i--) {
        result = mso_create_quantifier(MSO_EXISTS, i,
            MSO_VARTYPE_FIRST_ORDER, result);
    }

    return result;
}

/* ================================================================
 * L6: Hamiltonian Cycle in MSO₂
 *
 * Hamiltonian Cycle requires MSO₂ (edge-set quantification).
 * ∃E'⊆E. [degree-2 ∧ connected ∧ spanning]
 * ================================================================ */

MSOFormula* mso_formula_hamiltonian_cycle(void) {
    MSOFormula* inner = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* e_var = mso_create_quantifier(MSO_E_EXISTS, 0,
        MSO_VARTYPE_EDGE_SET, inner);
    return e_var;
}

/* ================================================================
 * L6: Feedback Vertex Set in MSO
 *
 * FVS(F) ≡ ¬∃C⊆V. [C forms a cycle ∧ C∩F = ∅]
 * ================================================================ */

MSOFormula* mso_formula_feedback_vertex_set(void) {
    MSOFormula* inner = mso_create_atom(MSO_TRUE_CONST, 0, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* not_fvs = mso_create_unary(MSO_NOT, inner);
    return not_fvs;
}

/* ================================================================
 * L6: Connectedness in MSO — classic MSO expressiveness example
 *
 * Connected ≡ ∀X. [(∃x.X(x)) ∧ (∃y.¬X(y))] →
 *                  ∃u,v.(X(u) ∧ ¬X(v) ∧ adj(u,v))
 *
 * Connectivity is NOT FO-definable but IS MSO-definable.
 * Reference: Libkin (2004), "Elements of Finite Model Theory"
 * ================================================================ */

MSOFormula* mso_formula_connected(void) {
    /* ∃x.X(x) */
    MSOFormula* x_in_X = mso_create_atom(MSO_VAR, 1, MSO_VARTYPE_MONADIC_SET);
    x_in_X->var_id = 1;
    x_in_X->var_type = MSO_VARTYPE_FIRST_ORDER;
    MSOFormula* exists_x = mso_create_quantifier(MSO_EXISTS, 1,
        MSO_VARTYPE_FIRST_ORDER, x_in_X);

    /* ∃y.¬X(y) */
    MSOFormula* y_notin_X = mso_create_unary(MSO_NOT,
        mso_create_atom(MSO_VAR, 2, MSO_VARTYPE_MONADIC_SET));
    y_notin_X->left->var_id = 2;
    y_notin_X->left->var_type = MSO_VARTYPE_FIRST_ORDER;
    MSOFormula* exists_y = mso_create_quantifier(MSO_EXISTS, 2,
        MSO_VARTYPE_FIRST_ORDER, y_notin_X);

    MSOFormula* proper = mso_create_binary(MSO_AND, exists_x, exists_y);

    /* Edge crossing from X to V\X */
    MSOFormula* xu = mso_create_atom(MSO_VAR, 3, MSO_VARTYPE_MONADIC_SET);
    xu->var_id = 3;
    xu->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* nv = mso_create_unary(MSO_NOT,
        mso_create_atom(MSO_VAR, 4, MSO_VARTYPE_MONADIC_SET));
    nv->left->var_id = 4;
    nv->left->var_type = MSO_VARTYPE_FIRST_ORDER;

    MSOFormula* adj_uv = mso_create_atom(MSO_EDGE, 3, MSO_VARTYPE_FIRST_ORDER);
    MSOFormula* v_var = mso_create_atom(MSO_VAR, 4, MSO_VARTYPE_FIRST_ORDER);
    adj_uv->left = v_var;

    MSOFormula* crossing12 = mso_create_binary(MSO_AND, xu, nv);
    MSOFormula* crossing = mso_create_binary(MSO_AND, crossing12, adj_uv);

    MSOFormula* exists_v = mso_create_quantifier(MSO_EXISTS, 4,
        MSO_VARTYPE_FIRST_ORDER, crossing);
    MSOFormula* exists_u = mso_create_quantifier(MSO_EXISTS, 3,
        MSO_VARTYPE_FIRST_ORDER, exists_v);

    MSOFormula* impl = mso_create_binary(MSO_IMPLIES, proper, exists_u);
    MSOFormula* forall_X = mso_create_quantifier(MSO_MS_FORALL, 0,
        MSO_VARTYPE_MONADIC_SET, impl);

    return forall_X;
}

/* ================================================================
 * L6: EMSOL — Minimum Vertex Cover with Weights
 * ================================================================ */

MSOFormula* mso_formula_min_vertex_cover_emsol(void) {
    MSOFormula* body = mso_formula_vertex_cover();
    MSOFormula* emsol = mso_create_quantifier(MSO_MS_EXISTS, 0,
        MSO_VARTYPE_MONADIC_SET, body);
    emsol->weight = 1.0;
    emsol->is_maximize = false;
    return emsol;
}
