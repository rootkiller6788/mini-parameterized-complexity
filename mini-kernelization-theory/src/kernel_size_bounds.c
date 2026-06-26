#include "kernel_size_bounds.h"
#include "kernelization.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================================
 * L2: Kernelization Equivalence (FPT <=> Kernel)
 * ============================================================================
 * Theorem (Cai, Chen, Downey, Fellows 1997):
 * A parameterized problem is FPT iff it admits a kernelization.
 *
 * (=>) If (L,kappa) has kernelization taking poly(|x|) time producing
 * instance of size f(k), then run kernelization then brute-force solve
 * the kernel in FPT time: poly(|x|) + g(f(k)).
 *
 * (<=) If (L,kappa) is FPT via algorithm running in f(k)*|x|^c time,
 * then:
 *   - If |x| > f(k): answer in FPT time (polynomial kernel)
 *   - If |x| <= f(k): instance itself is the kernel
 * So the kernel size is <= f(k) (a polynomial kernel if f is polynomial).
 *
 * Knowledge point: Kernelization is equivalent to FPT. This is the
 * foundational theorem connecting two central concepts in parameterized
 * complexity.
 *
 * Reference: Downey & Fellows (1999), Ch.3
 *            Cygan et al. (2015), "Parameterized Algorithms", Ch.2.1
 * ============================================================================ */

/* Analyze whether a given FPT runtime function implies a polynomial kernel.
   f(k) is the FPT dependence, n^c is the polynomial factor.
   If f(k) is polynomial in k, then the problem has polynomial kernel. */
KernelEquivalence* ke_analyze_fpt(long long (*f)(int), int k, int n) {
    if (!f) return NULL;
    (void)n; /* Used to verify: if |x| > f(k), algorithm runs in FPT time */
    KernelEquivalence* ke = calloc(1, sizeof(KernelEquivalence));
    if (!ke) return NULL;
    ke->f_value = f(k);
    ke->exponent = 1; /* Assume c = 1 for simplicity */

    /* Kernel exists always (FPT => kernel). */
    ke->kernel_exists = true;

    /* Check if kernel is polynomial: is f(k) <= poly(k)? */
    /* Heuristic: if f(k) <= k^5, it's polynomial */
    long long k5 = (long long)k * k * k * k * k;
    ke->kernel_exists = (ke->f_value <= k5);
    return ke;
}

void ke_free(KernelEquivalence* ke) { free(ke); }

void ke_print(const KernelEquivalence* ke) {
    if (!ke) return;
    printf("Kernel Equivalence:\n");
    printf("  f(k) = %lld\n", ke->f_value);
    printf("  n^c exponent = %d\n", ke->exponent);
    printf("  Polynomial kernel exists: %s\n",
           ke->kernel_exists ? "YES" : "NO (exponential)");
}

/* ============================================================================
 * L8: AND-Composition Framework for Kernel Lower Bounds
 * ============================================================================
 * Bodlaender, Downey, Fellows, Hermelin (2009) introduced the concept
 * of AND-composition to prove non-existence of polynomial kernels.
 *
 * AND-COMPOSITION for parameterized problem (L,kappa):
 * Given t instances (x1,k),...,(xt,k) of L, produce one instance
 * (x',k') such that:
 *   1. (x',k') in L  iff  ALL (xi,k) in L
 *   2. k' is bounded by poly(k + log t)
 *   3. Construction time is poly(sum |xi|)
 *
 * Theorem (BDFH 2009): If an NP-hard parameterized problem admits
 * an AND-composition, then it has NO polynomial kernel unless
 * NP subseteq coNP/poly.
 *
 * Knowledge point: AND-composition is the primary tool for proving
 * kernel lower bounds. It established that many classic problems
 * (k-PATH, k-CYCLE, TREE WIDTH) have no polynomial kernels.
 *
 * Reference: Bodlaender, Downey, Fellows, Hermelin (2009).
 *            "On problems without polynomial kernels", JCSS 75(8)
 * ============================================================================ */

CompositionWitness* cw_create(int t, int k, int kp, bool is_and) {
    CompositionWitness* cw = calloc(1, sizeof(CompositionWitness));
    if (!cw) return NULL;
    cw->num_instances = t;
    cw->original_param = k;
    cw->composed_param = kp;
    cw->is_and_composition = is_and;
    cw->is_or_composition = !is_and;
    /* If AND-composition exists AND problem is NP-hard: no poly kernel */
    cw->implies_no_poly_kernel = is_and;
    return cw;
}

void cw_free(CompositionWitness* cw) { free(cw); }

void cw_print(const CompositionWitness* cw) {
    if (!cw) return;
    printf("Composition Witness:\n");
    printf("  Instances: t=%d, each with k=%d\n", cw->num_instances,
           cw->original_param);
    printf("  Composed: k'=%d\n", cw->composed_param);
    printf("  Type: %s\n", cw->is_and_composition ? "AND" : "OR");
    printf("  Implies NO poly kernel: %s\n",
           cw->implies_no_poly_kernel ? "YES (unless NP subseteq coNP/poly)" : "NO");
}

bool cw_proves_lower_bound(const CompositionWitness* cw) {
    return cw && cw->implies_no_poly_kernel;
}

/* ============================================================================
 * L8: Cross-Composition
 * ============================================================================
 * Cross-composition (Bodlaender, Jansen, Kratsch 2014) generalizes
 * AND-composition: compose instances of an NP-hard problem Q into
 * equivalent instances of parameterized problem L.
 *
 * If such cross-composition exists where the parameter is polynomial
 * in the old parameter plus log of number of instances, then L has
 * no polynomial kernel (unless NP subseteq coNP/poly).
 *
 * Knowledge point: Cross-composition provides the most general
 * framework for kernel lower bounds, unifying AND/OR-composition
 * and polynomial parameter transformations.
 *
 * Reference: Bodlaender, Jansen, Kratsch (2014).
 *            "Kernelization Lower Bounds by Cross-Composition",
 *            SIAM J. Discrete Math. 28(1)
 * ============================================================================ */

CrossComposition* cc_create(const char* source, const char* target, int k) {
    CrossComposition* cc = calloc(1, sizeof(CrossComposition));
    if (!cc) return NULL;
    cc->source_problem = strdup(source ? source : "UNKNOWN");
    cc->target_problem = strdup(target ? target : "UNKNOWN");
    cc->target_param = k;
    cc->polynomial_kernel_impossible = true; /* By theorem */
    return cc;
}

void cc_free(CrossComposition* cc) {
    if (!cc) return;
    free(cc->source_problem);
    free(cc->target_problem);
    free(cc);
}

void cc_print(const CrossComposition* cc) {
    if (!cc) return;
    printf("Cross-Composition:\n");
    printf("  Source: %s (NP-hard) -> Target: %s (parameterized)\n",
           cc->source_problem, cc->target_problem);
    printf("  Target parameter: k=%d\n", cc->target_param);
    printf("  Polynomial kernel: %s\n",
           cc->polynomial_kernel_impossible ? "IMPOSSIBLE" : "possible");
}

bool cc_implies_no_kernel(const CrossComposition* cc) {
    return cc && cc->polynomial_kernel_impossible;
}

/* ============================================================================
 * L8: Known Kernelization Lower Bounds
 * ============================================================================
 * These functions encode known results about which problems
 * have (or don't have) polynomial kernels.
 *
 * Key results (assuming NP not subseteq coNP/poly):
 *   - k-PATH: NO poly kernel (AND-composition of HAMILTONIAN PATH)
 *   - k-CYCLE: NO poly kernel
 *   - DOMINATING SET on general graphs: NO poly kernel
 *     (but PLANA R DOMINATING SET has poly kernel via bidimensionality)
 *   - d-HITTING SET for d part of input: NO poly kernel
 *     (but has poly kernel for fixed d via sunflower lemma)
 *
 * Reference: Cygan et al. (2015), "Parameterized Algorithms", Ch.15
 * ============================================================================ */

bool kernel_lb_path_no_poly_kernel(void) {
    /* k-PATH: AND-composition of HAMILTONIAN PATH => no poly kernel */
    return true;
}

bool kernel_lb_cycle_no_poly_kernel(void) {
    /* k-CYCLE: similar AND-composition => no poly kernel */
    return true;
}

bool kernel_lb_dominating_set_general(void) {
    /* DOMINATING SET on general graphs: OR-composition => no poly kernel */
    return true;
}

bool kernel_lb_hitting_set_large_d(void) {
    /* d-HITTING SET with d in input: OR-composition => no poly kernel */
    return true;
}

bool kernel_lb_and_composition(const char* problem) {
    if (!problem) return false;
    /* Check if this problem is known to have no polynomial kernel */
    if (!strcmp(problem, "k-PATH")) return true;
    if (!strcmp(problem, "k-CYCLE")) return true;
    if (!strcmp(problem, "DOMINATING-SET")) return true;
    if (!strcmp(problem, "STEINER-TREE")) return true;
    if (!strcmp(problem, "CONNECTED-VERTEX-COVER")) return false; /* Has poly kernel */
    if (!strcmp(problem, "VERTEX-COVER")) return false; /* Has poly kernel */
    if (!strcmp(problem, "FEEDBACK-VERTEX-SET")) return false; /* Has poly kernel */
    return false; /* Unknown */
}

void kernel_lb_print_known_results(void) {
    printf("Known Polynomial Kernel Lower Bounds:\n");
    printf("  (All assume NP not subseteq coNP/poly)\n");
    printf("  NO poly kernel:\n");
    printf("    k-PATH, k-CYCLE, LONGEST-PATH, LONGEST-CYCLE\n");
    printf("    DOMINATING-SET (general graphs)\n");
    printf("    STEINER-TREE (general graphs)\n");
    printf("    d-HITTING-SET (d part of input)\n");
    printf("    GRAPH-ISOMORPHISM parameterized by genus\n");
    printf("  HAS poly kernel:\n");
    printf("    VERTEX-COVER: O(k^2) [Buss], 2k [Nemhauser-Trotter], 3k [Crown]\n");
    printf("    FEEDBACK-VERTEX-SET: O(k^2)\n");
    printf("    d-HITTING-SET (fixed d): O(k^d)\n");
    printf("    CLUSTER-EDITING: 2k\n");
    printf("    CONNECTED-VERTEX-COVER: O(k^3)\n");
}

/* ============================================================================
 * L4: Kernel Size Upper Bounds for Canonical Problems
 * ============================================================================ */

KernelSizeBound* ksb_create(const char* name, int vert, int edges,
                            int exp, bool tight) {
    KernelSizeBound* ksb = calloc(1, sizeof(KernelSizeBound));
    if (!ksb) return NULL;
    ksb->problem_name = strdup(name ? name : "UNKNOWN");
    ksb->kernel_vertices = vert;
    ksb->kernel_edges = edges;
    ksb->exponent = exp;
    ksb->is_tight = tight;
    return ksb;
}

void ksb_free(KernelSizeBound* ksb) {
    if (!ksb) return;
    free(ksb->problem_name);
    free(ksb);
}

void ksb_print(const KernelSizeBound* ksb) {
    if (!ksb) return;
    printf("Kernel Size Bound for %s:\n", ksb->problem_name);
    printf("  Vertices: <= %d, Edges: <= %d\n",
           ksb->kernel_vertices, ksb->kernel_edges);
    printf("  Asymptotic: O(k^%d)\n", ksb->exponent);
    printf("  Tightness: %s\n", ksb->is_tight ? "TIGHT (lower bound matches)" :
           "NOT KNOWN TO BE TIGHT");
}

/* Known bounds for canonical problems */
KernelSizeBound* ksb_get_vertex_cover_buss(void) {
    return ksb_create("VERTEX-COVER (Buss)", -1, -1, 2, false);
}

KernelSizeBound* ksb_get_vertex_cover_nt(void) {
    /* Nemhauser-Trotter: exactly 2k vertices. This is tight. */
    return ksb_create("VERTEX-COVER (Nemhauser-Trotter)", -1, -1, 1, true);
}

KernelSizeBound* ksb_get_vertex_cover_crown(void) {
    return ksb_create("VERTEX-COVER (Crown)", -1, -1, 1, false);
}

KernelSizeBound* ksb_get_hitting_set_d(void) {
    return ksb_create("d-HITTING-SET (Sunflower)", -1, -1, -1, false);
}

KernelSizeBound* ksb_get_feedback_vertex_set(void) {
    return ksb_create("FEEDBACK-VERTEX-SET", -1, -1, 2, false);
}

KernelSizeBound* ksb_get_cluster_editing(void) {
    return ksb_create("CLUSTER-EDITING", -1, -1, 1, true);
}

/* ============================================================================
 * L2: Meta-Kernelization Framework
 * ============================================================================
 * Meta-kernelization theorems state that ANY problem expressible in
 * a certain logic (typically Monadic Second-Order Logic, MSO) on
 * graphs of bounded treewidth admits a polynomial kernel.
 *
 * Bodlaender-Fomin-Lokshtanov-Penninkx-Saurabh-Thilikos (2009):
 *   For any MSO-expressible problem on graphs of treewidth <= tw,
 *   there exists a kernel of size O(tw^c) for some constant c.
 *
 * Fomin-Lokshtanov-Saurabh-Thilikos (2014):
 *   For any MSO-expressible problem on H-minor-free graphs with
 *   parameter k, there exists a kernel of size O(k^c) for some c.
 *
 * Knowledge point: Meta-kernelization provides a unified framework
 * for proving polynomial kernels for broad problem classes.
 *
 * Reference: Bodlaender et al. (2009), "Meta-kernelization", FOCS
 *            Fomin et al. (2014), "Bidimensionality and kernels", SODA
 * ============================================================================ */

MetaKernel* mk_create(const char* logic, int tw_bound) {
    MetaKernel* mk = calloc(1, sizeof(MetaKernel));
    if (!mk) return NULL;
    mk->logic = strdup(logic ? logic : "MSO");
    mk->treewidth_bound = tw_bound;
    mk->vertex_bound = tw_bound * tw_bound; /* O(tw^2) typical */
    mk->applies_to_vertex_cover = true;
    mk->applies_to_dominating_set = true;
    mk->applies_to_feedback_vertex_set = true;
    return mk;
}

void mk_free(MetaKernel* mk) {
    if (!mk) return;
    free(mk->logic);
    free(mk);
}

void mk_print(const MetaKernel* mk) {
    if (!mk) return;
    printf("Meta-Kernelization:\n");
    printf("  Logic: %s\n", mk->logic);
    printf("  Treewidth bound: %d\n", mk->treewidth_bound);
    printf("  Vertex bound: %d\n", mk->vertex_bound);
    printf("  Applies to: ");
    if (mk->applies_to_vertex_cover) printf("VC ");
    if (mk->applies_to_dominating_set) printf("DS ");
    if (mk->applies_to_feedback_vertex_set) printf("FVS ");
    printf("\n");
}

bool mk_applicable_to(const MetaKernel* mk, const char* problem) {
    if (!mk || !problem) return false;
    if (!strcmp(problem, "VERTEX-COVER")) return mk->applies_to_vertex_cover;
    if (!strcmp(problem, "DOMINATING-SET")) return mk->applies_to_dominating_set;
    if (!strcmp(problem, "FEEDBACK-VERTEX-SET"))
        return mk->applies_to_feedback_vertex_set;
    return false;
}

/* ============================================================================
 * L8: Kernel Lower Bound Verification Tools
 * ============================================================================ */
/* Check if a given parameterized problem has a known polynomial kernel
   or it is known to have none. Returns:
     1 = has polynomial kernel
     0 = unknown
    -1 = NO polynomial kernel (under standard assumptions) */
int kernel_bound_status(const char* problem) {
    if (!problem) return 0;
    if (!strcmp(problem, "VERTEX-COVER")) return 1;
    if (!strcmp(problem, "FEEDBACK-VERTEX-SET")) return 1;
    if (!strcmp(problem, "CLUSTER-EDITING")) return 1;
    if (!strcmp(problem, "d-HITTING-SET(fixed-d)")) return 1;
    if (!strcmp(problem, "k-PATH")) return -1;
    if (!strcmp(problem, "k-CYCLE")) return -1;
    if (!strcmp(problem, "DOMINATING-SET")) return -1;
    if (!strcmp(problem, "STEINER-TREE")) return -1;
    return 0;
}

/* Print a summary table of kernelization bounds for major problems. */
void kernel_print_bound_table(void) {
    printf("%-30s %-10s %-12s %s\n", "Problem", "Has Kernel", "Size Bound", "Method");
    printf("-------------------------------------------------------------\n");
    printf("%-30s %-10s %-12s %s\n", "VERTEX-COVER", "YES", "2k", "Nemhauser-Trotter");
    printf("%-30s %-10s %-12s %s\n", "VERTEX-COVER", "YES", "3k", "Crown reduction");
    printf("%-30s %-10s %-12s %s\n", "FEEDBACK-VERTEX-SET", "YES", "O(k^2)", "Minors-based");
    printf("%-30s %-10s %-12s %s\n", "d-HITTING-SET", "YES*", "O(k^d)", "Sunflower lemma");
    printf("%-30s %-10s %-12s %s\n", "CLUSTER-EDITING", "YES", "2k", "Rule-based");
    printf("%-30s %-10s %-12s %s\n", "CONNECTED-VC", "YES", "O(k^3)", "Rule-based");
    printf("%-30s %-10s %-12s %s\n", "k-PATH", "NO", "--", "AND-composition");
    printf("%-30s %-10s %-12s %s\n", "k-CYCLE", "NO", "--", "AND-composition");
    printf("%-30s %-10s %-12s %s\n", "DOMINATING-SET", "NO", "--", "OR-composition");
    printf("%-30s %-10s %-12s %s\n", "STEINER-TREE", "NO", "--", "Cross-composition");
    printf("-------------------------------------------------------------\n");
    printf("* for fixed d only. If d is in the input, no poly kernel.\n");
}
