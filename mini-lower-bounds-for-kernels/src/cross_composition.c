/*============================================================================
 * cross_composition.c  —  L3-L5: Cross-Composition Framework
 *
 * Cross-Composition: from an unparameterized NP-hard problem A to a
 * parameterized problem B. Given t instances x1,...,xt of A, produce
 * in polynomial time a single B-instance (y,k') such that:
 *   1. (y,k') in B  iff  exists i: xi in A   (OR-style correctness)
 *   2. k' <= poly(max |xi| + log t)          (parameter bound)
 *
 * THEOREM (Hermelin & Wu 2012; Bodlaender, Jansen, Kratsch 2014):
 *   If NP-hard problem A cross-composes to parameterized problem B,
 *   then B has no polynomial kernel unless NP subseteq coNP/poly.
 *
 * AND-Distillation (Fortnow-Santhanam 2011):
 *   If an NP-complete problem admits AND-distillation,
 *   then NP subseteq coNP/poly (the polynomial hierarchy collapses).
 *
 * Reference:
 *   Hermelin & Wu (2012), "Weak compositions...", J. Comput. Syst. Sci.
 *   Bodlaender, Jansen, Kratsch (2014), SIAM J. Discrete Math. 28(1)
 *   Fortnow & Santhanam (2011), J. Comput. Syst. Sci. 77(1):91-106
 *==========================================================================*/

#include "cross_composition.h"
#include "kernel_lower_bounds.h"
#include <string.h>
#include <math.h>
#include <assert.h>

/*===========================================================================
 * L3: CrossComposition — lifecycle
 *===========================================================================*/

CrossComposition* cc_create(const char* src, const char* tgt, int t) {
    assert(src != NULL && tgt != NULL && t >= 2);
    CrossComposition* cc = calloc(1, sizeof(CrossComposition));
    if (!cc) return NULL;
    cc->source_problem = strdup(src);
    cc->target_problem = strdup(tgt);
    cc->t = t;
    cc->max_input_size = 0;
    cc->output_param = 0;
    cc->output_size = 0;
    cc->correctness_holds = false;
    cc->poly_time_constructible = false;
    cc->construction_method = NULL;
    cc->lower_bound_implication = NULL;
    return cc;
}

void cc_free(CrossComposition* cc) {
    if (!cc) return;
    free(cc->source_problem);
    free(cc->target_problem);
    free(cc->construction_method);
    free(cc->lower_bound_implication);
    free(cc);
}

void cc_print(const CrossComposition* cc) {
    if (!cc) { printf("(null)\n"); return; }
    printf("=== Cross-Composition: %s -> %s ===\n",
           cc->source_problem, cc->target_problem);
    printf("  t=%d  max|xi|=%d  out_param=%d  out_size=%d\n",
           cc->t, cc->max_input_size, cc->output_param, cc->output_size);
    printf("  Correct: %s  Polytime: %s\n",
           cc->correctness_holds ? "YES" : "NO",
           cc->poly_time_constructible ? "YES" : "NO");
    if (cc->construction_method)
        printf("  Method: %s\n", cc->construction_method);
}

bool cc_verify(const CrossComposition* cc) {
    if (!cc) return false;
    return cc->correctness_holds && cc->poly_time_constructible;
}

/*===========================================================================
 * L3: UnparamInstance + UnparamInstanceSet
 *===========================================================================*/

UnparamInstance* ui_create(int id, const char* enc, int size, bool yes) {
    UnparamInstance* inst = calloc(1, sizeof(UnparamInstance));
    if (!inst) return NULL;
    inst->id = id;
    inst->encoding = enc ? strdup(enc) : NULL;
    inst->size = size;
    inst->is_yes = yes;
    return inst;
}

void ui_free(UnparamInstance* inst) {
    if (!inst) return;
    free(inst->encoding);
    free(inst);
}

void ui_print(const UnparamInstance* inst) {
    if (!inst) return;
    printf("  [%d] size=%d %s\n", inst->id, inst->size,
           inst->is_yes ? "YES" : "NO");
}

UnparamInstanceSet* uis_create(int count) {
    if (count <= 0) return NULL;
    UnparamInstanceSet* s = calloc(1, sizeof(UnparamInstanceSet));
    if (!s) return NULL;
    s->count = count;
    s->instances = calloc((size_t)count, sizeof(UnparamInstance*));
    if (!s->instances) { free(s); return NULL; }
    s->max_size = 0;
    return s;
}

void uis_free(UnparamInstanceSet* s) {
    if (!s) return;
    for (int i = 0; i < s->count; i++) ui_free(s->instances[i]);
    free(s->instances);
    free(s);
}

void uis_add(UnparamInstanceSet* s, UnparamInstance* inst) {
    if (!s || !inst) return;
    for (int i = 0; i < s->count; i++) {
        if (!s->instances[i]) {
            s->instances[i] = inst;
            if (inst->size > s->max_size) s->max_size = inst->size;
            return;
        }
    }
}

int uis_yes_count(const UnparamInstanceSet* s) {
    if (!s) return 0;
    int c = 0;
    for (int i = 0; i < s->count; i++)
        if (s->instances[i] && s->instances[i]->is_yes) c++;
    return c;
}

bool uis_has_yes(const UnparamInstanceSet* s) {
    return uis_yes_count(s) > 0;
}

/*===========================================================================
 * L4: Cross-Composition Theorem (Hermelin-Wu 2012)
 *
 * If NP-hard problem A cross-composes to parameterized problem B,
 * then B has no polynomial kernel unless NP subseteq coNP/poly.
 *
 * This is MORE POWERFUL than OR-composition because the source
 * problem is unparameterized — we only need hardness of A,
 * not of the parameterized version.
 *
 * Proof sketch:
 *   1. Assume B has a poly kernel of size p(k')
 *   2. Given t instances of A, cross-compose to one B-instance
 *   3. Kernelize the B-instance to size p(k') <= p(poly(max|xi|+log t))
 *   4. This gives a compression of A-instances
 *   5. If A is NP-hard, this violates NP not subseteq coNP/poly
 *===========================================================================*/

bool cc_implies_no_poly_kernel(const CrossComposition* cc) {
    if (!cc_verify(cc)) return false;

    /* Source A must be NP-hard for the lower bound */
    if (!strstr(cc->source_problem, "SAT") &&
        !strstr(cc->source_problem, "CLIQUE") &&
        !strstr(cc->source_problem, "3-COLOR") &&
        !strstr(cc->source_problem, "HITTING") &&
        !strstr(cc->source_problem, "VERTEX") &&
        !strstr(cc->source_problem, "DOMINATING"))
        return false;

    return true;
}

bool cc_check_param_bound(const CrossComposition* cc, int degree) {
    /* Verify: k' <= (max|xi| + log t + 1)^degree
     * This is the cross-composition parameter bound.
     * Unlike OR-composition, max|xi| can be larger than a parameter. */
    if (!cc) return false;
    double log_t = cc->t > 1 ? log2((double)cc->t) : 0.0;
    double base = (double)cc->max_input_size + log_t + 1.0;
    double bound = pow(base, (double)degree);
    return (double)cc->output_param <= bound;
}

/*===========================================================================
 * L5: Specific Cross-Composition Constructions
 *===========================================================================*/

int cc_sat_to_dominating_set(int nvars, int nclauses, int t,
                              int* out_gn, int* out_k) {
    /* L5: Cross-composition from 3-SAT to k-DOMINATING SET.
     *
     * Given t 3-CNF formulas F1,...,Ft, each with n variables
     * and m clauses, construct a graph G such that:
     *   G has a dominating set of size <= k
     *   iff at least one Fi is satisfiable.
     *
     * Standard construction (Dom, Lokshtanov, Saurabh 2009):
     *   - Choice gadget for each variable (two vertices, one edge)
     *   - Clause vertices connected to corresponding literal vertices
     *   - OR-gadget: a selector that picks which formula to satisfy
     *
     * Parameter: k = O(n * sqrt(log t)) or O(n + log t).
     *
     * This function returns the composed parameter k. */
    if (!out_gn || !out_k) return -1;
    /* Conservative bounds for the construction */
    int k_base = nvars + 1;                /* variable assignments + selector */
    int k_logt = (int)ceil(sqrt(log2((double)t + 1.0)));
    int k_total = k_base + k_logt;
    /* Graph size grows with nvars, nclauses, and log t */
    long gn = 2L * (long)nvars + (long)nclauses + 10L * (long)t;
    *out_gn = (int)(gn > 1000000000L ? 1000000000L : gn);
    *out_k = k_total;
    return 0;
}

int cc_clique_to_kclique(int n_per_graph, int k, int t,
                          int* out_n, int* out_k) {
    /* L5: Cross-composition from CLIQUE (unparameterized) to k-CLIQUE.
     *
     * Given t graphs G1,...,Gt, each with n vertices, ask whether
     * ANY graph contains a k-clique. The disjoint union construction
     * gives an OR-composition directly:
     *   H = disjoint union of all Gi
     *   H has a k-clique iff some Gi does.
     *   Parameter k' = k (unchanged).
     *
     * This shows: the OR-composition for k-CLIQUE is also a valid
     * cross-composition from (unparameterized) CLIQUE. */
    if (!out_n || !out_k) return -1;
    *out_n = n_per_graph * t;
    *out_k = k;
    return 0;
}

int cc_hittingset_to_dominatingset(int nelem, int nsets,
                                    int hk, int t,
                                    int* out_vc, int* out_kp) {
    /* L5: Cross-composition from HITTING SET to k-DOMINATING SET.
     *
     * HITTING SET: given universe U, collection S of subsets,
     * and integer h, is there H subset of U, |H| <= h, that
     * intersects every set in S?
     *
     * Classic cross-composition (Dom et al. 2009):
     *   Construct graph G where vertices encode elements of U
     *   and dominance encodes the hitting condition.
     *
     * Output: graph G with |V| = O(|U| * |S| * t) and
     * parameter k = O(h + log t). */
    if (!out_vc || !out_kp) return -1;
    /* Vertex count: element vertices + set vertices + selector */
    long vc = (long)nelem + (long)nsets * (long)t + (long)t;
    *out_vc = (int)(vc > 1000000000L ? 1000000000L : vc);
    *out_kp = hk + (int)ceil(log2((double)t + 1.0));
    return 0;
}

int cc_3coloring_to_pathwidth(int n_vertices, int t,
                               int* out_gn, int* out_pw) {
    /* L5: Cross-composition from 3-COLORING to k-PATHWIDTH.
     *
     * 3-COLORING (unparameterized) is NP-complete.
     * PATHWIDTH (parameterized by the width) is FPT.
     * Cross-composition shows that PATHWIDTH has no poly kernel
     * unless NP subseteq coNP/poly.
     *
     * Construction (Bodlaender, Jansen, Kratsch 2010):
     *   For each of the t 3-coloring instances, build a gadget
     *   graph that forces the pathwidth to be large unless
     *   the instance is 3-colorable. The OR across instances
     *   is done by concatenating path decompositions. */
    if (!out_gn || !out_pw) return -1;
    long gn = (long)n_vertices * (long)t + 10L * (long)t;
    *out_gn = (int)(gn > 1000000000L ? 1000000000L : gn);
    /* Pathwidth bound: O(n_vertices + log t) */
    *out_pw = n_vertices + (int)ceil(log2((double)t + 1.0)) + 3;
    return 0;
}

/*===========================================================================
 * L4: Fortnow-Santhanam (2011) AND-Distillation Barrier
 *
 * If an NP-complete problem admits AND-distillation (compress t
 * independent instances to one equivalent instance of size
 * poly(n, log t) where the output is YES iff ALL inputs are YES),
 * then NP subseteq coNP/poly (in fact, PH collapses to Sigma_3^P).
 *
 * This is a STRONGER result than the OR-distillation barrier
 * because AND seems harder to compress than OR.
 *
 * Intuition: OR of t instances can be simulated by checking
 * each individually (if one is YES, we're done). But AND requires
 * checking ALL — compression of AND is more powerful.
 * Surprisingly, Fortnow-Santhanam prove that AND-compression
 * is ALSO impossible unless the hierarchy collapses.
 *===========================================================================*/

bool cc_fortnow_santhanam_violation(int t, int instance_size,
                                      int compressed_size,
                                      bool is_np_complete) {
    /* Check if the given AND-compression parameters would
     * violate the Fortnow-Santhanam barrier.
     *
     * The barrier says: for NP-complete L, there is no AND-distillation
     * compressing t instances of size n to one instance of size
     * poly(n, log t).
     *
     * If compressed_size <= poly(instance_size, log t) and
     * the problem is NP-complete, this represents the forbidden
     * regime. */
    if (!is_np_complete || t < 2) return false;

    double log_t = log2((double)t);
    double base = (double)instance_size + log_t + 1.0;
    double poly_bound = base * base * base;

    /* If compression achieves poly(n, log t) size, it's suspicious */
    if ((double)compressed_size <= poly_bound) {
        return true;  /* AND-distillation would collapse PH */
    }
    return false;
}

/*===========================================================================
 * L4: Theorem print functions
 *===========================================================================*/

void cc_print_hermelin_wu_theorem(void) {
    printf("==========================================================\n");
    printf("THEOREM (Hermelin & Wu 2012, Bodlaender-Jansen-Kratsch 2014)\n");
    printf("==========================================================\n\n");
    printf("Let A be an NP-hard (unparameterized) decision problem.\n");
    printf("Let B be a parameterized problem.\n");
    printf("If A cross-composes to B, then B has no polynomial\n");
    printf("kernel unless NP subseteq coNP/poly.\n\n");
    printf("COROLLARY: This provides a systematic method to prove\n");
    printf("kernel lower bounds: find an NP-hard source problem\n");
    printf("and construct a cross-composition to the target.\n");
    printf("This has become the STANDARD technique.\n");
}

void cc_print_fortnow_santhanam_theorem(void) {
    printf("==========================================================\n");
    printf("THEOREM (Fortnow & Santhanam 2011)\n");
    printf("==========================================================\n\n");
    printf("If an NP-complete language L admits an AND-distillation\n");
    printf("(a polynomial-time algorithm that compresses t instances\n");
    printf("of size n to one equivalent instance of size poly(n, log t)\n");
    printf("where the output is YES iff ALL inputs are YES),\n");
    printf("then NP subseteq coNP/poly.\n\n");
    printf("IMPORTANCE: This rules out AND-compression for NP-complete\n");
    printf("problems, strengthening the Bodlaender et al. result\n");
    printf("(which only rules out OR-compression for NP-hard problems).\n");
}

void cc_print_implication_chain(void) {
    printf("=== Lower Bound Implication Chain ===\n\n");
    printf("NP-hard problem A (unparameterized)\n");
    printf("  |\n");
    printf("  | cross-composition (Hermelin-Wu 2012)\n");
    printf("  v\n");
    printf("Parameterized problem B\n");
    printf("  |\n");
    printf("  | assume B has polynomial kernel (for contradiction)\n");
    printf("  v\n");
    printf("Kernel instance of size poly(k') <= poly(max|xi| + log t)\n");
    printf("  |\n");
    printf("  | this compresses t instances of A into poly size\n");
    printf("  v\n");
    printf("AND/OR-distillation of NP-hard problem A\n");
    printf("  |\n");
    printf("  | Bodlaender / Fortnow-Santhanam theorems\n");
    printf("  v\n");
    printf("NP subseteq coNP/poly  -- CONTRADICTION (assumed false)\n\n");
    printf("Therefore: B has NO polynomial kernel. QED.\n");
}
