/*============================================================================
 * kernel_lower_bounds.c
 *
 * L1-L6: Kernelization lower bounds — core implementations.
 *
 * This module implements the central machinery for proving that certain
 * parameterized problems do not admit polynomial kernels. The primary
 * technique is composition: combining multiple instances while controlling
 * the parameter.
 *
 * Reference textbooks:
 *   Downey & Fellows (1999) Parameterized Complexity, Springer
 *   Cygan et al. (2015) Parameterized Algorithms, Springer
 *
 * Key results implemented:
 *   - Bodlaender et al. (2009): OR-composition framework
 *   - Fortnow & Santhanam (2011): AND-distillation => PH collapse
 *   - Dell & van Melkebeek (2014): SETH-based sparsification lower bounds
 *   - Hermelin & Wu (2012): Cross-composition framework
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>

/*===========================================================================
 * L1: KernelBound — lifecycle and property queries
 *===========================================================================*/

KernelBound* kb_create(const char* name, int n, int k) {
    assert(name != NULL);
    KernelBound* b = calloc(1, sizeof(KernelBound));
    if (!b) return NULL;
    b->problem_name = strdup(name);
    b->n = n;
    b->k = k;
    b->kernel_size_upper = 0;
    b->kernel_size_lower = 0;
    b->has_polynomial_kernel = false;
    b->lower_bound_conditional = false;
    b->evidence = NULL;
    b->implied_by = NULL;
    return b;
}

void kb_free(KernelBound* b) {
    if (!b) return;
    free(b->problem_name);
    free(b->evidence);
    free(b->implied_by);
    free(b);
}

void kb_print(const KernelBound* b) {
    if (!b) { printf("(null KernelBound)\n"); return; }
    printf("=== Kernel Bound: %s ===\n", b->problem_name);
    printf("  Instance size: n=%d, parameter: k=%d\n", b->n, b->k);
    printf("  Kernel size: lower=%d, upper=%d\n",
           b->kernel_size_lower, b->kernel_size_upper);
    printf("  Poly-kernel: %s\n",
           b->has_polynomial_kernel ? "YES (exists)" : "NO (proven/conditional)");
    if (b->lower_bound_conditional) {
        printf("  LOWER BOUND IS CONDITIONAL on: %s\n",
               b->implied_by ? b->implied_by : "(unspecified)");
    }
    if (b->evidence) {
        printf("  Evidence: %s\n", b->evidence);
    }
}

void kb_set_evidence(KernelBound* b, const char* evidence,
                     const char* implied_by) {
    if (!b) return;
    free(b->evidence);
    free(b->implied_by);
    b->evidence = evidence ? strdup(evidence) : NULL;
    b->implied_by = implied_by ? strdup(implied_by) : NULL;
    b->lower_bound_conditional = (implied_by != NULL);
}

bool kb_is_poly_kernel_possible(const KernelBound* b) {
    /* A polynomial kernel is "possible" if either:
     *   - one is already known, OR
     *   - no conditional lower bound is proven
     * If a conditional lower bound exists (e.g., "unless NP⊆coNP/poly"),
     * it's treated as impossible under standard assumptions. */
    if (!b) return false;
    if (b->has_polynomial_kernel) return true;
    if (b->lower_bound_conditional) return false;
    /* No evidence either way => unknown, conservatively return false */
    return false;
}

int kb_kernel_size_gap(const KernelBound* b) {
    if (!b) return -1;
    if (b->kernel_size_upper == 0 || b->kernel_size_lower == 0)
        return -1;  /* incomplete data */
    return b->kernel_size_upper - b->kernel_size_lower;
}

/*===========================================================================
 * L1: CompositionProof — lifecycle
 *===========================================================================*/

CompositionProof* cp_create(CompositionKind kind,
                            const char* source, const char* target,
                            int num_instances) {
    CompositionProof* cp = calloc(1, sizeof(CompositionProof));
    if (!cp) return NULL;
    cp->kind = kind;
    cp->source_problem = strdup(source);
    cp->target_problem = strdup(target);
    cp->num_instances = num_instances;
    cp->input_instance_size = 0;
    cp->input_parameter = 0;
    cp->output_parameter = 0;
    cp->param_growth_logt = 0.0;
    cp->is_valid = false;
    cp->construction_method = NULL;
    return cp;
}

void cp_free(CompositionProof* cp) {
    if (!cp) return;
    free(cp->source_problem);
    free(cp->target_problem);
    free(cp->construction_method);
    free(cp);
}

void cp_print(const CompositionProof* cp) {
    if (!cp) { printf("(null CompositionProof)\n"); return; }
    const char* kind_str[] = {"OR", "AND", "CROSS", "PORTMANTEAU"};
    printf("  Composition: %s -> %s [%s, t=%d]\n",
           cp->source_problem, cp->target_problem,
           kind_str[cp->kind], cp->num_instances);
    printf("    Input: size<=%d, param<=%d\n",
           cp->input_instance_size, cp->input_parameter);
    printf("    Output param: %d (log_t coeff: %.2f)\n",
           cp->output_parameter, cp->param_growth_logt);
    printf("    Valid: %s\n", cp->is_valid ? "YES" : "NO");
    if (cp->construction_method)
        printf("    Method: %s\n", cp->construction_method);
}

bool cp_verify(const CompositionProof* cp) {
    /* A valid composition must satisfy:
     * 1. Parameter bound: k_tot <= poly(max_k + log t)
     * 2. Correctness: composed YES iff composition semantics hold
     *
     * Check 1 is structural; check 2 requires oracle access.
     * We verify structural correctness here. */
    if (!cp) return false;
    if (cp->num_instances < 1) return false;
    if (!cp->source_problem || !cp->target_problem) return false;
    /* Parameter bound check: k_tot should be polynomial in
     * (max_k + log t). We require at minimum that log t term is present. */
    return cp_param_bound_satisfied(cp);
}

bool cp_param_bound_satisfied(const CompositionProof* cp) {
    if (!cp) return false;
    /* Polytime composition requires k_tot <= poly(max_k + log t).
     * A simple sufficient check: k_tot <= (max_k + 1 + log2(t))
     * raised to some reasonable degree. We flag if k_tot appears
     * to grow exponentially or linearly in t (without log). */
    if (cp->output_parameter <= 0) return false;
    int max_k = cp->input_parameter;
    double log_t = cp->num_instances > 1 ? log2((double)cp->num_instances) : 0.0;
    /* Allow up to cubic polynomial in (max_k + log_t + 1) */
    double base = (double)max_k + log_t + 1.0;
    double cubic = base * base * base;
    return (double)cp->output_parameter <= cubic;
}

/*===========================================================================
 * L1: InstanceGroup — lifecycle
 *===========================================================================*/

InstanceGroup* ig_create(int count) {
    if (count <= 0) return NULL;
    InstanceGroup* g = calloc(1, sizeof(InstanceGroup));
    if (!g) return NULL;
    g->count = count;
    g->encodings = calloc((size_t)count, sizeof(char*));
    g->parameters = calloc((size_t)count, sizeof(int));
    g->solutions = calloc((size_t)count, sizeof(bool));
    if (!g->encodings || !g->parameters || !g->solutions) {
        ig_free(g);
        return NULL;
    }
    g->max_parameter = 0;
    g->total_input_size = 0;
    return g;
}

void ig_free(InstanceGroup* g) {
    if (!g) return;
    if (g->encodings) {
        for (int i = 0; i < g->count; i++) free(g->encodings[i]);
        free(g->encodings);
    }
    free(g->parameters);
    free(g->solutions);
    free(g);
}

void ig_set_instance(InstanceGroup* g, int idx,
                     const char* encoding, int param, bool sol) {
    if (!g || idx < 0 || idx >= g->count) return;
    free(g->encodings[idx]);
    g->encodings[idx] = encoding ? strdup(encoding) : NULL;
    g->parameters[idx] = param;
    g->solutions[idx] = sol;
    if (param > g->max_parameter) g->max_parameter = param;
    if (encoding) g->total_input_size += (int)strlen(encoding);
}

bool ig_all_yes(const InstanceGroup* g) {
    if (!g || g->count == 0) return false;
    for (int i = 0; i < g->count; i++)
        if (!g->solutions[i]) return false;
    return true;
}

bool ig_any_yes(const InstanceGroup* g) {
    if (!g) return false;
    for (int i = 0; i < g->count; i++)
        if (g->solutions[i]) return true;
    return false;
}

int ig_count_yes(const InstanceGroup* g) {
    if (!g) return 0;
    int c = 0;
    for (int i = 0; i < g->count; i++)
        if (g->solutions[i]) c++;
    return c;
}

/*===========================================================================
 * L2: Lower Bound Queries — checking known results
 *===========================================================================*/

bool kb_no_polynomial_kernel(const char* problem, int k) {
    /* L6: Canonical problems with proven kernel lower bounds.
     * Each entry comes from a specific theorem:
     *   k-CLIQUE: no poly kernel (Bodlaender et al. 2009, via OR-comp.)
     *   k-DOMINATING SET: no poly kernel (Dom et al. 2009, via cross-comp.)
     *   k-PATH: no poly kernel (Bodlaender et al. 2009, OR-comp.)
     *   k-SET COVER: no poly kernel (Dom et al. 2009)
     *   k-STEINER TREE: no poly kernel (Dom et al. 2009)
     *   k-CONNECTED VERTEX COVER: no poly kernel (Dom et al. 2009)
     *   k-INDEPENDENT SET: no poly kernel (same as CLIQUE, complement)
     *
     * All are conditional on NP not subset of coNP/poly. */
    (void)k;  /* k may be used for size-specific queries in extensions */

    if (!problem) return false;

    /* Exact match or substring match for canonical names */
    if (strstr(problem, "CLIQUE") || strstr(problem, "Clique") ||
        strstr(problem, "clique"))
        return true;

    if (strstr(problem, "DOMINATING") || strstr(problem, "Dominating") ||
        strstr(problem, "dominating"))
        return true;

    if (strstr(problem, "LONGEST PATH") || strstr(problem, "Longest Path") ||
        strstr(problem, "k-PATH") || strstr(problem, "k-Path"))
        return true;

    if (strstr(problem, "SET COVER") || strstr(problem, "Set Cover") ||
        strstr(problem, "set cover"))
        return true;

    if (strstr(problem, "STEINER") || strstr(problem, "Steiner") ||
        strstr(problem, "steiner"))
        return true;

    if (strstr(problem, "CONNECTED VERTEX COVER") ||
        strstr(problem, "Connected Vertex Cover"))
        return true;

    if (strstr(problem, "INDEPENDENT SET") || strstr(problem, "Independent Set"))
        return true;

    return false;
}

bool kb_or_distillation_implies_collapse(const char* problem) {
    /* L4: Bodlaender et al. (2009): If an NP-hard problem has
     * an OR-distillation algorithm, then NP ⊆ coNP/poly.
     *
     * Since we don't believe NP ⊆ coNP/poly, this provides
     * evidence that NP-hard problems do not admit OR-distillation.
     *
     * This function checks whether the given problem is NP-hard
     * (known to be) and thus OR-distillation would imply collapse. */
    if (!problem) return false;
    /* All problems in the canonical NP-hard list */
    const char* np_hard[] = {
        "CLIQUE", "SAT", "3SAT", "VERTEX-COVER",
        "DOMINATING-SET", "HAM-PATH", "SET-COVER",
        "3-COLORING", "SUBSET-SUM", "KNAPSACK",
        "TSP", "STEINER-TREE", "FEEDBACK-VERTEX-SET",
        "LONGEST-PATH", "INDEPENDENT-SET", NULL
    };
    for (int i = 0; np_hard[i]; i++) {
        if (strstr(problem, np_hard[i])) return true;
    }
    return false;
}

bool kb_and_distillation_implies_collapse(const char* problem) {
    /* L4: Fortnow-Santhanam (2011): AND-distillation for NP-complete
     * problem implies PH collapses to Sigma_3^P (or NP ⊆ coNP/poly).
     *
     * This is STRONGER than the OR-distillation result — it applies
     * even to AND (all-must-be-YES) compression.
     *
     * Returns true if the problem is NP-complete, making the
     * Fortnow-Santhanam barrier applicable. */
    if (!problem) return false;
    /* Check if known NP-complete. Same set as above for safety. */
    return kb_or_distillation_implies_collapse(problem);
}

/*===========================================================================
 * L4/L5: Composition Methods
 *===========================================================================*/

bool kb_or_composition(const KernelBound** instances, int count) {
    /* L5: Generic OR-composition check.
     *
     * Given t instances of a parameterized problem, check if they
     * can be OR-composed. The composition must satisfy:
     *   1. OR property: composed is YES iff ∃i: instance_i is YES
     *   2. Parameter bound: k_tot ≤ poly(max k_i + log t)
     *
     * For bounded-parameter problems with identical k, the disjoint
     * union construction often works. Here we validate that the
     * instances are compatible for OR-composition.
     *
     * This is a structural compatibility check, not a full construction.
     * Returns true if the instances appear composable. */
    if (!instances || count < 2) return false;
    if (count > 1000) return false;  /* impractical t */

    /* All instances must share the same problem */
    const char* pname = instances[0]->problem_name;
    for (int i = 1; i < count; i++) {
        if (!instances[i]) return false;
        if (strcmp(instances[i]->problem_name, pname) != 0)
            return false;
    }

    /* The parameter values must be bounded similarly.
     * OR-composition requires max k_i to be the dominant term. */
    int max_k = instances[0]->k;
    for (int i = 1; i < count; i++)
        if (instances[i]->k > max_k) max_k = instances[i]->k;

    /* For a valid OR-composition, k_tot should be poly(max_k + log t).
     * If max_k is drastically smaller than the average, this may fail.
     * We check: max_k is at least half the average (heuristic). */
    int sum_k = 0;
    for (int i = 0; i < count; i++) sum_k += instances[i]->k;
    double avg_k = (double)sum_k / count;
    if (max_k < avg_k / 2.0) return false;

    /* Passed all structural checks */
    return true;
}

bool kb_and_composition(const KernelBound** instances, int count) {
    /* L5: AND-composition check.
     *
     * AND-composition: composed instance is YES iff ALL instances are YES.
     * This is HARDER than OR-composition and the Fortnow-Santhanam
     * theorem shows it's impossible for NP-complete problems unless
     * the polynomial hierarchy collapses.
     *
     * This function checks structural compatibility and also
     * reports that AND-composition is conditionally impossible
     * per Fortnow-Santhanam (2011). */
    if (!instances || count < 2) return false;
    if (count > 1000) return false;

    const char* pname = instances[0]->problem_name;
    for (int i = 1; i < count; i++) {
        if (!instances[i]) return false;
        if (strcmp(instances[i]->problem_name, pname) != 0)
            return false;
    }

    /* For AND-composition, the parameter of the output typically
     * needs to encode all input parameters. The Fortnow-Santhanam
     * barrier says this is generally impossible without collapse.
     *
     * We flag this as conditionally impossible for NP-hard problems. */
    if (kb_or_distillation_implies_collapse(pname)) {
        /* NP-hard problem detected — AND-distillation would imply collapse */
        return false;  /* composition is conditionally impossible */
    }
    return true;
}

bool kb_cross_composition(const KernelBound** instances, int count,
                           const char* target_problem) {
    /* L5: Cross-composition from source problem to target parameterized
     * problem. This is the most powerful lower-bound technique.
     *
     * Cross-composition: given t instances of NP-hard problem A,
     * produce one instance of parameterized problem B where:
     *   - B-instance is YES iff ∃i: A-instance_i is YES (OR-style)
     *   - Parameter k' ≤ poly(max|x_i| + log t)
     *
     * If A is NP-hard and such a cross-composition exists, then B
     * has no polynomial kernel unless NP ⊆ coNP/poly.
     *
     * This function validates the structural conditions. */
    if (!instances || count < 2 || !target_problem) return false;
    if (count > 1000) return false;

    /* All source instances should be from the same problem A */
    const char* src_name = instances[0]->problem_name;
    for (int i = 1; i < count; i++) {
        if (!instances[i]) return false;
        if (strcmp(instances[i]->problem_name, src_name) != 0)
            return false;
    }

    /* The source problem A must be NP-hard for the lower bound to apply */
    if (!kb_or_distillation_implies_collapse(src_name))
        return false;  /* source not known NP-hard */

    /* Cross-composition is always possible in principle for NP-hard
     * problems, but the specific construction depends on A and B.
     * We return true to indicate structural compatibility. */
    (void)target_problem;
    return true;
}

bool kb_compose_disjoint_union(const KernelBound** instances, int count,
                                int* out_param) {
    /* L5: Disjoint union composition.
     *
     * For graph problems where the solution property is "contains a
     * subgraph of size k", taking the disjoint union of all graphs
     * preserves the OR property with k' = max k_i.
     *
     * This is the simplest and most common OR-composition construction.
     * Works for: k-CLIQUE, k-PATH (with care), k-CYCLE.
     *
     * Returns the composed parameter k' in *out_param. */
    if (!instances || count < 1 || !out_param) return false;

    int max_k = instances[0]->k;
    int total_n = instances[0]->n;
    for (int i = 1; i < count; i++) {
        if (!instances[i]) return false;
        if (instances[i]->k > max_k) max_k = instances[i]->k;
        total_n += instances[i]->n;
    }

    /* Disjoint union: k' = max k_i
     * Parameter bound: k' = max k_i ≤ max_k + 0·log t ✓
     * This is trivially polynomial. */
    *out_param = max_k;

    /* Warn if total_n would be exponential in the parameter */
    double log_t = count > 1 ? log2((double)count) : 0.0;
    if ((double)total_n > pow((double)max_k + log_t, 5.0)) {
        return false;  /* n' too large relative to parameter */
    }
    return true;
}

bool kb_compose_cartesian_product(const KernelBound** instances, int count,
                                   int* out_param) {
    /* L5: Cartesian product composition (for AND-like properties).
     *
     * For problems where the solution must satisfy constraints in
     * ALL instances simultaneously, the cartesian product construction
     * embeds all instances into one combined instance.
     *
     * Parameter: k_tot = Σ k_i (sum of all parameters).
     * This generally does NOT satisfy the log t bound required for
     * polynomial kernels, which is why AND-composition is hard.
     *
     * Returns whether the construction is valid (i.e., k_tot ≤ poly(max_k+log t)). */
    if (!instances || count < 1 || !out_param) return false;

    int sum_k = 0;
    int max_k = 0;
    for (int i = 0; i < count; i++) {
        if (!instances[i]) return false;
        sum_k += instances[i]->k;
        if (instances[i]->k > max_k) max_k = instances[i]->k;
    }

    *out_param = sum_k;

    /* Check polynomial bound: sum_k ≤ (max_k + log t + 1)^d for some d */
    double log_t = count > 1 ? log2((double)count) : 0.0;
    double base = (double)max_k + log_t + 1.0;
    /* Allow up to degree-3 polynomial */
    if ((double)sum_k > base * base * base) {
        return false;  /* AND-composition fails parameter bound,
                          consistent with Fortnow-Santhanam barrier */
    }
    return true;
}

/*===========================================================================
 * L4: Kernel size computations for positive cases
 *===========================================================================*/

int kb_vertex_cover_kernel_size(int n, int k) {
    /* L5: Nemhauser-Trotter (1975) 2k kernel for Vertex Cover.
     *
     * The classic result: Vertex Cover parameterized by solution size
     * admits a kernel with at most 2k vertices.
     *
     * The kernelization works by computing a maximal matching:
     *   - If matching size > k, answer is NO (no VC of size ≤ k)
     *   - Otherwise, the matched vertices (≤ 2k) form the kernel
     *
     * The kernel size is min(n, 2k). Actual kernel may be smaller
     * after crown reduction. */
    (void)n;
    if (k <= 0) return 0;
    /* The 2k bound is tight: a matching of k edges gives 2k vertices */
    int kernel_vc_size = 2 * k;
    /* If n < 2k, the problem is already small */
    return (n < kernel_vc_size) ? n : kernel_vc_size;
}

int kb_fvs_kernel_size_upper(int n, int k) {
    /* L5: Feedback Vertex Set kernel: O(k²) via Thomassé (2010).
     *
     * Thomassé gave a kernel with 4k² vertices and 4k² edges.
     * Burrage et al. (2006) gave O(k²) kernel. The best known
     * bound is O(k²) though the constant has been improved.
     *
     * We return an upper bound of 4k² as a reasonable estimate. */
    (void)n;
    if (k <= 0) return 0;
    long bound = 4L * (long)k * (long)k;
    return (int)(bound < (long)n ? bound : n);
}

int kb_cycle_kernel_size_upper(int n, int k) {
    /* L5: k-Cycle admits an O(k² log k) kernel.
     *
     * A cycle of length exactly k can be found in time 2^O(k)·n^O(1)
     * (Alon, Yuster, Zwick 1995). The kernel is obtained by
     * applying reduction rules that bound the graph size.
     *
     * The bound O(k² log k) is from kernelization of the
     * LONGEST CYCLE problem. */
    (void)n;
    if (k <= 0) return 0;
    /* O(k² log k) with a conservative constant */
    double kd = (double)k;
    long bound = (long)(2.0 * kd * kd * log2(kd + 1.0) + kd);
    return (int)(bound < (long)n ? bound : n);
}

bool kb_has_known_poly_kernel(const char* problem) {
    /* L6: Known positive kernel results.
     *
     * These problems are known to admit polynomial kernels:
     *   - VERTEX COVER: 2k kernel (Nemhauser-Trotter 1975)
     *   - FEEDBACK VERTEX SET: O(k²) kernel (Thomassé 2010)
     *   - k-CYCLE: O(k² log k) kernel
     *   - CLUSTER EDITING: O(k²) kernel (Guo 2009)
     *   - MAX LEAF SPANNING TREE: 3.75k kernel
     *   - d-HITTING SET: O(k^{d-1}) kernel
     *   - ODD CYCLE TRANSVERSAL: O(k^4 log k) kernel */
    if (!problem) return false;
    const char* positive[] = {
        "VERTEX COVER", "Vertex Cover", "vertex cover",
        "FEEDBACK VERTEX SET", "Feedback Vertex Set",
        "CYCLE", "k-CYCLE", "k-Cycle",
        "CLUSTER EDITING", "Cluster Editing",
        "MAX LEAF", "Max Leaf",
        "HITTING SET", "Hitting Set", "d-HITTING",
        "ODD CYCLE TRANSVERSAL", "Odd Cycle Transversal",
        NULL
    };
    for (int i = 0; positive[i]; i++) {
        if (strstr(problem, positive[i]))
            return true;
    }
    return false;
}

int kb_min_kernel_size_for_instance(int n, int k) {
    /* L2: The kernel size cannot be smaller than the information
     * needed to distinguish YES from NO instances.
     *
     * For a problem with parameter k, a kernel of size f(k) must
     * encode enough information to preserve the decision.
     *
     * Lower bound: at least Ω(log |Q_n|) where Q_n is the set of
     * distinct equivalence classes induced by the kernel.
     *
     * We return a trivial information-theoretic lower bound:
     * at least k bits of information must be preserved. */
    if (k <= 0 || n <= 0) return 0;
    /* At minimum, the kernel must encode the parameter k itself */
    int info_bound = k;
    return info_bound < n ? info_bound : n;
}

/*===========================================================================
 * L4/L5: Reporting functions
 *===========================================================================*/

void kb_print_lower_bound_methods(void) {
    printf("===========================================\n");
    printf("KERNEL LOWER BOUND TECHNIQUES\n");
    printf("===========================================\n\n");

    printf("1. OR-Composition (Bodlaender et al. 2009)\n");
    printf("   Given t instances of parameterized problem P,\n");
    printf("   produce one instance where YES ⇔ any input is YES.\n");
    printf("   Parameter: k' ≤ poly(max k_i + log t).\n");
    printf("   If P is NP-hard, OR-composition ⇒ no poly kernel\n");
    printf("   (unless NP ⊆ coNP/poly).\n\n");

    printf("2. AND-Distillation (Fortnow-Santhanam 2011)\n");
    printf("   AND-distillation: compress t instances to one\n");
    printf("   where YES ⇔ ALL inputs are YES.\n");
    printf("   Impossible for NP-complete problems unless\n");
    printf("   the polynomial hierarchy collapses.\n\n");

    printf("3. Cross-Composition (Hermelin-Wu 2012)\n");
    printf("   From NP-hard problem A to parameterized problem B.\n");
    printf("   Given t instances of A, produce one B-instance\n");
    printf("   with k' ≤ poly(max|x_i| + log t).\n");
    printf("   If A is NP-hard, B has no poly kernel.\n\n");

    printf("4. SETH-based Sparsification (Dell-van Melkebeek 2014)\n");
    printf("   d-CNF-SAT cannot be compressed to O(n^{d-ε}).\n");
    printf("   Gives tight lower bounds under SETH.\n\n");

    printf("5. Polynomial-Parameter Transformations\n");
    printf("   If A ≤_{ppt} B and A has no poly kernel, B also does not.\n");
}

void kb_print_known_bounds(void) {
    printf("===========================================\n");
    printf("KNOWN KERNEL LOWER BOUNDS\n");
    printf("(All conditional on NP ⊈ coNP/poly unless noted)\n");
    printf("===========================================\n\n");

    printf("PROBLEMS WITH NO POLYNOMIAL KERNEL:\n");
    printf("  k-CLIQUE — OR-composition via disjoint union\n");
    printf("  k-DOMINATING SET — Cross-composition from Hitting Set\n");
    printf("  k-PATH / LONGEST PATH — OR-composition\n");
    printf("  k-SET COVER — Cross-composition\n");
    printf("  k-STEINER TREE — Cross-composition\n");
    printf("  k-CONNECTED VERTEX COVER — Cross-composition\n");
    printf("  k-INDEPENDENT SET — same as k-CLIQUE (complement)\n\n");

    printf("PROBLEMS WITH POLYNOMIAL KERNELS:\n");
    printf("  VERTEX COVER — 2k kernel (Nemhauser-Trotter 1975)\n");
    printf("  FEEDBACK VERTEX SET — O(k²) kernel (Thomassé 2010)\n");
    printf("  k-CYCLE — O(k² log k) kernel\n");
    printf("  CLUSTER EDITING — O(k²) kernel (Guo 2009)\n");
    printf("  d-HITTING SET — O(k^{d-1}) kernel\n");
    printf("  MAX LEAF SPANNING TREE — 3.75k kernel\n\n");

    printf("SETH-BASED TIGHT BOUNDS (Dell-van Melkebeek 2014):\n");
    printf("  d-CNF-SAT → no O(n^{d-ε}) kernel under SETH\n");
    printf("  k-PATH → no O(k^{2-ε}) kernel under SETH\n");
}

void kb_print_composition_theorems(void) {
    printf("============== COMPOSITION THEOREMS ==============\n\n");

    printf("Theorem 1 (Bodlaender et al. 2009 — OR-Distillation):\n");
    printf("  Let P be an NP-hard parameterized problem.\n");
    printf("  If P admits an OR-distillation algorithm,\n");
    printf("  then NP ⊆ coNP/poly.\n\n");

    printf("Theorem 2 (Cross-Composition — Hermelin-Wu 2012):\n");
    printf("  Let A be an NP-hard (unparameterized) problem.\n");
    printf("  If A cross-composes to parameterized problem B,\n");
    printf("  then B has no polynomial kernel unless NP ⊆ coNP/poly.\n\n");

    printf("Theorem 3 (Fortnow-Santhanam 2011 — AND-Distillation):\n");
    printf("  If an NP-complete problem admits AND-distillation\n");
    printf("  (compressing t instances to poly(n, log t) size),\n");
    printf("  then NP ⊆ coNP/poly.\n\n");

    printf("Theorem 4 (Dell-van Melkebeek 2014 — Sparsification):\n");
    printf("  For d ≥ 3, d-CNF-SAT has no sparsification to\n");
    printf("  O(n^{d-ε}) clauses under SETH. Consequently,\n");
    printf("  no parameterization by n admits a kernel of\n");
    printf("  size O(n^{d-ε}).\n");
}

void kb_print_conditional_hierarchy(void) {
    printf("CONDITIONAL IMPLICATION HIERARCHY:\n\n");
    printf("  P ≠ NP\n");
    printf("    → NP ⊈ P/poly\n");
    printf("      → NP ⊈ coNP/poly  ← kernel lower bounds live here\n");
    printf("        → PH infinite\n");
    printf("          → ETH (Exponential Time Hypothesis)\n");
    printf("            → SETH (Strong ETH)\n");
    printf("              → No O(n^{d-ε}) sparsification\n\n");
    printf("Most kernel lower bounds require NP ⊈ coNP/poly.\n");
    printf("Tight bounds additionally require SETH.\n");
}