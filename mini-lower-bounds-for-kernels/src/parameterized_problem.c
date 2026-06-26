/*============================================================================
 * parameterized_problem.c  —  L1-L3: Parametrized Problems & Kernelization
 *
 * A parameterized problem is (Q, kappa) where Q ⊆ Σ* and κ: Σ* → N is
 * polynomial-time computable. The central equivalence:
 *   FPT  ⇔  admits a kernelization (of some computable size)
 * is proved in Downey & Fellows (1999), Theorem 3.1.8.
 *
 * Reference: Downey & Fellows (1999) Parameterized Complexity
 *            Flum & Grohe (2006) Parameterized Complexity Theory
 *==========================================================================*/

#include "parameterized_problem.h"
#include <assert.h>
#include <math.h>

/*===========================================================================
 * L1: ParameterizedProblem — lifecycle
 *===========================================================================*/

ParameterizedProblem* pp_create(const char* name) {
    assert(name != NULL);
    ParameterizedProblem* p = calloc(1, sizeof(ParameterizedProblem));
    if (!p) return NULL;
    p->name = strdup(name);
    p->description = NULL;
    p->alphabet_size = 2;
    p->is_FPT = false;
    p->is_W1_hard = false;
    p->has_poly_kernel = false;
    p->kernel_upper_bound_ref = NULL;
    p->kernel_lower_bound_ref = NULL;
    p->kappa = par_by_k;
    p->decider = NULL;
    return p;
}

void pp_free(ParameterizedProblem* p) {
    if (!p) return;
    free(p->name);
    free(p->description);
    free(p->kernel_upper_bound_ref);
    free(p->kernel_lower_bound_ref);
    free(p);
}

void pp_print(const ParameterizedProblem* p) {
    if (!p) { printf("(null ParameterizedProblem)\n"); return; }
    printf("=== %s ===\n", p->name);
    printf("  FPT:%s  W[1]-hard:%s  Poly-kernel:%s\n",
           p->is_FPT ? "Y" : "N",
           p->is_W1_hard ? "Y" : "N",
           p->has_poly_kernel ? "Y" : "N");
    if (p->description) printf("  Desc: %s\n", p->description);
}

void pp_set_parameter_func(ParameterizedProblem* p, ParameterFunc f) {
    if (p) p->kappa = f;
}

void pp_set_decider(ParameterizedProblem* p, DecisionFunc f) {
    if (p) p->decider = f;
}

/*===========================================================================
 * L1: Default parameter extraction
 *===========================================================================*/

int pp_default_parameter(const char* enc, int n) {
    (void)enc;
    return n;
}

/*===========================================================================
 * L1: KernelResult — output of a kernelization algorithm
 *
 * A kernelization maps (x,k) -> (x',k') in poly(|x|+k) time such that
 * (x,k) in Q iff (x',k') in Q, and |x'|, k' <= g(k) for computable g.
 *===========================================================================*/

KernelResult* kr_create(void) {
    KernelResult* r = calloc(1, sizeof(KernelResult));
    if (!r) return NULL;
    r->kernel_encoding = NULL;
    r->kernel_n = 0;
    r->kernel_k = 0;
    r->original_answer = false;
    r->reduction_ratio = 1.0;
    return r;
}

void kr_free(KernelResult* r) {
    if (!r) return;
    free(r->kernel_encoding);
    free(r);
}

void kr_print(const KernelResult* r) {
    if (!r) { printf("(null)\n"); return; }
    printf("  Kernel: n'=%-4d k'=%-4d ans=%s ratio=%.3f\n",
           r->kernel_n, r->kernel_k,
           r->original_answer ? "YES" : "NO", r->reduction_ratio);
}

bool kr_valid(const KernelResult* r, int original_k) {
    if (!r) return false;
    if (r->kernel_k > original_k && original_k > 0) return false;
    if (r->kernel_n <= 0) return false;
    return r->reduction_ratio <= 1.0;
}

/*===========================================================================
 * L2: FPTReduction — parameterized reduction between problems
 *
 * An FPT-reduction R: (Q1,k1) -> (Q2,k2) satisfies:
 *   1. (x,k) in Q1 iff R(x,k)=(x',k') in Q2
 *   2. R runs in FPT time f(k)*|x|^O(1)
 *   3. k' <= g(k) for computable g
 *
 * If g is a polynomial, the reduction preserves polynomial kernels.
 *===========================================================================*/

FPTReduction* fptr_create(ParameterizedProblem* src, ParameterizedProblem* tgt) {
    if (!src || !tgt) return NULL;
    FPTReduction* r = calloc(1, sizeof(FPTReduction));
    if (!r) return NULL;
    r->source = src;
    r->target = tgt;
    r->transform = NULL;
    r->param_bound = 0.0;
    r->is_preserving_kernel = false;
    return r;
}

void fptr_free(FPTReduction* r) { free(r); }

void fptr_print(const FPTReduction* r) {
    if (!r) return;
    printf("  FPT-Red: %s -> %s  k-bound:%.2f  kernel-pres:%s\n",
           r->source->name, r->target->name, r->param_bound,
           r->is_preserving_kernel ? "Y" : "N");
}

bool fptr_apply(const FPTReduction* r, const char* x, int k,
                 char** out_x, int* out_k) {
    if (!r || !r->transform || !x || !out_x || !out_k) return false;
    return r->transform(x, k, out_x, out_k) != 0;
}

bool fptr_is_poly_kernel_preserving(const FPTReduction* r) {
    if (!r) return false;
    return r->is_preserving_kernel;
}

/*===========================================================================
 * L2: Distillation — compressing t instances into one
 *
 * OR-distillation: output YES iff exists i such that input_i is YES
 * AND-distillation: output YES iff forall i, input_i is YES
 *
 * Both are impossible for NP-hard problems under complexity assumptions:
 * - OR-distillation impossible unless NP subseteq coNP/poly (Bodlaender 2009)
 * - AND-distillation impossible unless PH collapses (Fortnow-Santhanam 2011)
 *===========================================================================*/

Distillation* dist_create(int t, int input_k, bool is_or) {
    if (t < 2) return NULL;
    Distillation* d = calloc(1, sizeof(Distillation));
    if (!d) return NULL;
    d->t = t;
    d->input_k = input_k;
    d->output_k = 0;
    d->is_or_distillation = is_or;
    d->construct = NULL;
    return d;
}

void dist_free(Distillation* d) { free(d); }

void dist_print(const Distillation* d) {
    if (!d) return;
    printf("  Distill: %s  t=%d  k-in:%d  k-out:%d\n",
           d->is_or_distillation ? "OR" : "AND",
           d->t, d->input_k, d->output_k);
}

bool dist_is_polynomial(const Distillation* d) {
    if (!d) return false;
    double lt = d->t > 1 ? log2((double)d->t) : 0.0;
    double base = (double)d->input_k + lt + 1.0;
    return (double)d->output_k <= base * base * base;
}

/*===========================================================================
 * L1: Standard parameterizations
 *===========================================================================*/

int par_by_k(const char* enc, int n) {
    /* Standard: parameter = solution-size bound k */
    (void)enc;
    return n;
}

int par_by_log_n(const char* enc, int n) {
    /* Logarithmic: parameter = log|x| — small-parameter regime */
    (void)enc;
    if (n <= 1) return 1;
    return (int)floor(log2((double)n)) + 1;
}

int par_by_treewidth(const char* enc, int n) {
    /* Treewidth — Courcelle's theorem gives FPT for MSO2 properties */
    (void)enc;
    return n;
}

int par_by_solution_size(const char* enc, int n) {
    /* Solution size — equivalent to par_by_k for most problems */
    (void)enc;
    return n;
}

/*===========================================================================
 * L2: FPT classification queries
 *===========================================================================*/

bool fpt_implies_kernel_existence(const ParameterizedProblem* p) {
    /* THEOREM (Downey-Fellows 1999): P in FPT iff P admits a kernelization.
     * (=>) FPT(f): if n <= f(k) output (x,k); else solve + output trivial.
     * (<=) Kernel(g): kernelize then brute-force the kernel.
     * This is THE fundamental equivalence of parameterized complexity. */
    if (!p) return false;
    return p->is_FPT;
}

bool w1_hard_prevents_poly_kernel(const ParameterizedProblem* p) {
    /* W[1]-hard => not FPT (assuming FPT != W[1]) => no kernel.
     * BUT: the kernelization frontier does NOT exactly match the W-hierarchy.
     * Some FPT problems lack poly kernels; some W[1]-hard problems can have
     * poly kernels under alternative parameterizations. */
    if (!p) return false;
    return p->is_W1_hard && !p->is_FPT;
}

int fpt_brute_force_bound(int n, int k) {
    /* Compute n^k — the naive brute-force search space.
     * NOT FPT because exponent depends on k.
     * True FPT: f(k)*n^c where c is CONSTANT. */
    if (k < 0 || n < 0) return 0;
    if (k == 0) return 1;
    if (n == 0) return 0;
    long r = 1;
    for (int i = 0; i < k && r <= 1000000000L; i++) r *= n;
    return (int)(r > 2000000000L ? 2000000000L : r);
}

/*===========================================================================
 * L2: Kernelizability characterization
 *
 * A parameterized problem is kernelizable (has SOME kernel) iff it is FPT.
 * The question "does P have a POLYNOMIAL kernel?" is much more subtle and
 * is the subject of kernel lower bounds.
 *
 * Known characterizations:
 *   - FPT = kernelizable (any computable bound)
 *   - Poly-kernel FPT subset FPT (strict under NP not subseteq coNP/poly)
 *   - Bodlaender et al. (2009): OR-distillation => no poly kernel
 *   - Hermelin & Wu (2012): cross-composition => no poly kernel
 *===========================================================================*/

bool pp_is_kernelizable(const ParameterizedProblem* p) {
    /* A problem is kernelizable iff it is FPT (any computable size).
     * This returns the "has any kernel" answer, not the "has polynomial
     * kernel" answer. For polynomial kernel existence, see
     * kernel_size_bound.h: ksb_has_poly_kernel(). */
    return p ? p->is_FPT : false;
}
