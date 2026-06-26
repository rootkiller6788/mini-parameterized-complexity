/*============================================================================
 * or_composition.c  —  L3-L5: OR-Composition Framework
 *
 * An OR-composition for parameterized problem P takes t instances
 * (x1,k1),...,(xt,kt) and produces in polynomial time a single
 * instance (y,k') such that:
 *   1. (y,k') in P  iff  exists i: (xi,ki) in P    (OR property)
 *   2. k' <= poly(max_i ki + log t)                 (parameter bound)
 *
 * THEOREM (Bodlaender, Downey, Fellows, Hermelin 2009):
 *   If an NP-hard parameterized problem admits an OR-distillation
 *   algorithm, then NP subseteq coNP/poly.
 *
 * Reference: Bodlaender et al., J. Comput. Syst. Sci. 75(8):423-434, 2009
 *            Fortnow & Santhanam, J. Comput. Syst. Sci. 77(1):91-106, 2011
 *==========================================================================*/

#include "or_composition.h"
#include "kernel_lower_bounds.h"
#include <string.h>
#include <math.h>
#include <assert.h>

/*===========================================================================
 * L3: ORComposition — lifecycle
 *===========================================================================*/

ORComposition* orc_create(const char* problem, int t) {
    assert(problem != NULL && t >= 2);
    ORComposition* c = calloc(1, sizeof(ORComposition));
    if (!c) return NULL;
    c->problem_name = strdup(problem);
    c->t = t;
    c->max_input_k = 0;
    c->composed_k = 0;
    c->composed_n = 0;
    c->or_property_holds = false;
    c->param_bound_holds = false;
    c->polytime_constructible = false;
    c->construction_desc = NULL;
    c->poly_exponent = 1.0;
    return c;
}

void orc_free(ORComposition* c) {
    if (!c) return;
    free(c->problem_name);
    free(c->construction_desc);
    free(c);
}

void orc_print(const ORComposition* c) {
    if (!c) { printf("(null ORComposition)\n"); return; }
    printf("=== OR-Composition: %s ===\n", c->problem_name);
    printf("  t=%d instances  max_k=%d\n", c->t, c->max_input_k);
    printf("  Composed: n'=%d  k'=%d\n", c->composed_n, c->composed_k);
    printf("  OR-property: %s  Param-bound: %s  Polytime: %s\n",
           c->or_property_holds ? "YES" : "NO",
           c->param_bound_holds ? "YES" : "NO",
           c->polytime_constructible ? "YES" : "NO");
    if (c->construction_desc)
        printf("  Construction: %s\n", c->construction_desc);
}

bool orc_verify(const ORComposition* c) {
    if (!c) return false;
    /* An OR-composition is valid iff all three conditions hold:
     *   1. OR property (correctness)
     *   2. Parameter bound (polynomial in max_k + log t)
     *   3. Polynomial-time constructible */
    return c->or_property_holds && c->param_bound_holds
           && c->polytime_constructible;
}

/*===========================================================================
 * L3: ORInstance + ORInstanceSet — building blocks
 *===========================================================================*/

ORInstance* ori_create(int id, int n, int k, bool is_yes, const char* enc) {
    ORInstance* inst = calloc(1, sizeof(ORInstance));
    if (!inst) return NULL;
    inst->id = id;
    inst->n = n;
    inst->k = k;
    inst->is_yes = is_yes;
    inst->encoding = enc ? strdup(enc) : NULL;
    return inst;
}

void ori_free(ORInstance* inst) {
    if (!inst) return;
    free(inst->encoding);
    free(inst);
}

void ori_print(const ORInstance* inst) {
    if (!inst) return;
    printf("  [%d] n=%d k=%d %s\n", inst->id, inst->n, inst->k,
           inst->is_yes ? "YES" : "NO");
}

ORInstanceSet* oris_create(int count) {
    if (count <= 0) return NULL;
    ORInstanceSet* s = calloc(1, sizeof(ORInstanceSet));
    if (!s) return NULL;
    s->count = count;
    s->instances = calloc((size_t)count, sizeof(ORInstance*));
    if (!s->instances) { free(s); return NULL; }
    s->max_k = 0;
    s->total_n = 0;
    return s;
}

void oris_free(ORInstanceSet* s) {
    if (!s) return;
    for (int i = 0; i < s->count; i++) ori_free(s->instances[i]);
    free(s->instances);
    free(s);
}

void oris_add(ORInstanceSet* s, ORInstance* inst) {
    if (!s || !inst) return;
    for (int i = 0; i < s->count; i++) {
        if (!s->instances[i]) {
            s->instances[i] = inst;
            if (inst->k > s->max_k) s->max_k = inst->k;
            s->total_n += inst->n;
            return;
        }
    }
}

int oris_yes_count(const ORInstanceSet* s) {
    if (!s) return 0;
    int c = 0;
    for (int i = 0; i < s->count; i++)
        if (s->instances[i] && s->instances[i]->is_yes) c++;
    return c;
}

bool oris_has_yes(const ORInstanceSet* s) {
    return oris_yes_count(s) > 0;
}

/*===========================================================================
 * L4: OR-Composition Theorem (Bodlaender et al. 2009)
 *
 * If OR-distillation exists for an NP-hard parameterized problem,
 * then NP subseteq coNP/poly. Since we don't believe this collapse,
 * OR-distillation provides strong evidence that no polynomial
 * kernel exists.
 *
 * The proof uses the following idea:
 *   1. Take the OR of all (exponentially many) instances of a fixed size
 *   2. Use self-reducibility of NP-complete problems
 *   3. The distilled output is of polynomial size
 *   4. This gives a polynomial-sized witness for the complement
 *      (which is coNP-hard), putting coNP in NP/poly = coNP/poly
 *===========================================================================*/

bool orc_implies_no_poly_kernel(const ORComposition* c) {
    /* Check if this OR-composition is valid and the problem is NP-hard.
     * If both hold, the Bodlaender theorem says: no polynomial kernel
     * (unless NP subseteq coNP/poly). */
    if (!orc_verify(c)) return false;

    /* Check if problem is NP-hard (heuristic name matching) */
    if (!strstr(c->problem_name, "CLIQUE") &&
        !strstr(c->problem_name, "PATH") &&
        !strstr(c->problem_name, "DOMINATING") &&
        !strstr(c->problem_name, "SET-COVER") &&
        !strstr(c->problem_name, "STEINER") &&
        !strstr(c->problem_name, "VERTEX"))
        return false;  /* Not known NP-hard */

    return true;  /* Lower bound applies */
}

bool orc_check_param_bound(const ORComposition* c, int degree) {
    /* Verify: k' <= (max_k + log2(t) + 1)^degree
     * This is the polynomial parameter bound condition. */
    if (!c) return false;
    double log_t = c->t > 1 ? log2((double)c->t) : 0.0;
    double base = (double)c->max_input_k + log_t + 1.0;
    double bound = pow(base, (double)degree);
    return (double)c->composed_k <= bound;
}

/*===========================================================================
 * L4: Bodlaender-Yap condition
 *
 * The Bodlaender-Yap (or "weak OR-cross") condition checks whether
 * the OR-composition satisfies a stronger parameter bound:
 *   k' <= max_i k_i + O(log t)
 * rather than poly(max_i k_i + log t).
 *
 * This stronger condition applies to problems like k-CLIQUE
 * where the disjoint union gives k' = max_i k_i exactly.
 *===========================================================================*/

bool orc_bodlaender_yap_condition(const ORComposition* c) {
    if (!c) return false;
    /* Check if k' <= max_k_i + O(log t) */
    int diff = c->composed_k - c->max_input_k;
    double log_t = c->t > 1 ? log2((double)c->t) : 0.0;
    /* Allow logarithmic additive term */
    return (double)diff <= 2.0 * log_t + 1.0;
}

/*===========================================================================
 * L5: Specific OR-Composition Constructions
 *===========================================================================*/

int orc_clique_disjoint_union(int n1, int k1, int n2, int k2,
                               int* out_n, int* out_k) {
    /* L5: OR-composition for k-CLIQUE via disjoint union.
     *
     * Given graphs G1=(V1,E1) and G2=(V2,E2), construct
     * H = (V1∪V2, E1∪E2) (disjoint union, no cross edges).
     * H contains a k-clique iff G1 or G2 contains a k-clique.
     *
     * Parameter: k' = max(k1, k2) — TRIVIALLY satisfies bound.
     * n' = n1 + n2
     *
     * This is the CANONICAL example of OR-composition. */
    if (!out_n || !out_k) return -1;
    *out_n = n1 + n2;
    *out_k = (k1 > k2) ? k1 : k2;
    return 0;
}

int orc_path_or_composition(int n1, int k1, int n2, int k2,
                             int* out_n, int* out_k) {
    /* L5: OR-composition for k-PATH via disjoint union.
     *
     * Given two graphs, take their disjoint union. A simple path
     * of length k exists in the union iff one exists in either
     * component (no cross edges means paths can't cross).
     *
     * Parameter: k' = max(k1, k2) — satisfies bound.
     * n' = n1 + n2 */
    if (!out_n || !out_k) return -1;
    *out_n = n1 + n2;
    *out_k = (k1 > k2) ? k1 : k2;
    return 0;
}

int orc_setcover_union(int u1, int k1, int u2, int k2,
                        int* out_u, int* out_k) {
    /* L5: OR-composition for SET COVER via universe union.
     *
     * Two set-cover instances (U1,S1,k1) and (U2,S2,k2).
     * Take U = U1∪U2 (disjoint union), S = S1∪S2.
     * A set cover of size k exists iff either instance has one.
     *
     * Parameter: k' = max(k1, k2) — satisfies bound.
     * |U| = |U1| + |U2| */
    if (!out_u || !out_k) return -1;
    *out_u = u1 + u2;
    *out_k = (k1 > k2) ? k1 : k2;
    return 0;
}

/*===========================================================================
 * L5: OR-Composition Validation
 *
 * Validates a constructed OR-composition against a set of instances
 * using a decision oracle. Checks:
 *   1. OR property: composed YES iff any input YES
 *   2. Parameter bound: k' <= poly(max_k + log t)
 *   3. Construction is well-defined
 *===========================================================================*/

bool orc_validate_construction(const ORComposition* c,
                                const ORInstanceSet* instances,
                                const char* composed_enc,
                                int composed_n, int composed_k,
                                DecisionFunc oracle) {
    if (!c || !instances || !oracle) return false;

    /* Check 1: OR property */
    bool any_yes = false;
    for (int i = 0; i < instances->count; i++) {
        if (instances->instances[i] &&
            instances->instances[i]->is_yes) {
            any_yes = true;
            break;
        }
    }
    bool composed_yes = oracle(composed_enc, composed_n, composed_k);
    if (composed_yes != any_yes) return false;

    /* Check 2: Parameter bound */
    double log_t = instances->count > 1
                   ? log2((double)instances->count) : 0.0;
    double base = (double)instances->max_k + log_t + 1.0;
    if ((double)composed_k > base * base * base) return false;

    /* Check 3: Construction validity */
    if (composed_k < instances->max_k) return false;
    if (composed_n <= 0) return false;

    return true;
}

/*===========================================================================
 * L4: Distillation Violation Check
 *
 * The Bodlaender-Fortnow-Santhanam barrier:
 *   If an NP-hard problem has a distillation algorithm that compresses
 *   t instances into output of size poly(max|x_i|, log t), then
 *   NP subseteq coNP/poly.
 *
 * This function checks whether a given set of parameters would
 * violate this barrier (i.e., whether a distillation with those
 * parameters is conditionally impossible).
 *===========================================================================*/

bool orc_distillation_violation_check(int t, int max_input_size,
                                       int output_size,
                                       bool problem_is_np_hard) {
    if (!problem_is_np_hard) return false;
    if (t < 2) return false;

    /* A distillation must compress:
     *   output_size <= poly(max_input_size, log t)
     *
     * If output_size > poly(max_input_size, log t), it's not
     * a valid distillation anyway — but that doesn't "violate"
     * the barrier.
     *
     * The violation occurs when a distillation EXISTS for an
     * NP-hard problem. Since we can't verify existence here,
     * we check the size condition: if output_size IS small
     * compared to t*max_input_size (the naive concatenation),
     * then there's significant compression — the kind that
     * would violate NP not subseteq coNP/poly if the
     * distillation algorithm actually existed. */

    double log_t = log2((double)t);
    double base = (double)max_input_size + log_t + 1.0;
    double poly_bound = base * base * base;

    /* Significant compression: output < poly(max_size, log t)
     * but t*max_input_size >> output */
    long naive_size = (long)t * (long)max_input_size;
    if ((double)output_size <= poly_bound &&
        naive_size > (long)output_size * 10) {
        return true;  /* This level of compression would be suspicious */
    }
    return false;
}

/*===========================================================================
 * L4: Theorem display
 *===========================================================================*/

void orc_print_theorem(void) {
    printf("==========================================================\n");
    printf("THEOREM (Bodlaender, Downey, Fellows, Hermelin 2009)\n");
    printf("==========================================================\n\n");
    printf("Let P be an NP-hard parameterized problem.\n");
    printf("If P admits an OR-distillation algorithm, then\n");
    printf("NP subseteq coNP/poly.\n\n");
    printf("COROLLARY: Under the assumption NP NOT subseteq coNP/poly,\n");
    printf("no NP-hard problem with an OR-composition can have a\n");
    printf("polynomial kernel.\n\n");
    printf("REFERENCE: J. Comput. Syst. Sci. 75(8):423-434, 2009\n");
}

void orc_print_proof_sketch(void) {
    printf("--- Proof Sketch (Bodlaender et al. 2009) ---\n\n");
    printf("1. Let L be an NP-complete language.\n");
    printf("2. Let P = (Q, kappa) be NP-hard parameterized.\n");
    printf("3. Assume P has an OR-distillation algorithm D.\n");
    printf("4. For each n, consider the set S_n of all L-instances\n");
    printf("   of length n. This set has size <= 2^n.\n");
    printf("5. Use the NP-hardness reduction from L to P\n");
    printf("   on each instance in S_n.\n");
    printf("6. Apply the OR-distillation D to the resulting\n");
    printf("   P-instances. The output is a single P-instance\n");
    printf("   of size poly(n + log|S_n|) = poly(n).\n");
    printf("7. This gives a poly(n)-size witness for L-complement.\n");
    printf("8. Therefore coNP subseteq NP/poly, implying\n");
    printf("   NP subseteq coNP/poly (by the Karp-Lipton theorem).\n");
}
