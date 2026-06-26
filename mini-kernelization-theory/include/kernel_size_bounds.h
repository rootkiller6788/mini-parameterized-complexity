#ifndef KERNEL_SIZE_BOUNDS_H
#define KERNEL_SIZE_BOUNDS_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "kernelization.h"

/* ============================================================================
 * L4/L8: Kernel Size Bounds — Lower Bounds and Limitations
 * ============================================================================
 *
 * KEY THEOREMS ABOUT KERNEL SIZE:
 *
 * 1. EQUIVALENCE THEOREM: A parameterized problem is FPT iff it has
 *    a kernelization algorithm. (Cai, Chen, Downey, Fellows 1997)
 *
 * 2. AND-COMPOSITION LOWER BOUND (Bodlaender, Downey, Fellows,
 *    Hermelin 2009): If a parameterized problem has an AND-composition
 *    and is NP-hard, then it has no polynomial kernel unless
 *    NP ⊆ coNP/poly.
 *
 * 3. OR-COMPOSITION LOWER BOUND: Similar framework for OR-compositions.
 *
 * 4. SPECIFIC LOWER BOUNDS:
 *    - k-PATH has no polynomial kernel unless NP ⊆ coNP/poly
 *    - k-CYCLE has no polynomial kernel
 *    - CONNECTED VERTEX COVER has polynomial kernel O(k^3)
 *    - DOMINATING SET on general graphs has no poly kernel
 *    - DOMINATING SET on planar graphs has poly kernel
 *
 * Reference: Bodlaender et al. (2009). "On problems without polynomial
 *            kernels", J. Comput. Syst. Sci.
 *            Bodlaender, Jansen, Kratsch (2014), "Kernelization Lower
 *            Bounds by Cross-Composition", SIAM J. Discrete Math.
 * ============================================================================ */

/* ---- L2: Kernelization Equivalence (FPT <=> Kernel) ---- */
/* Given an FPT algorithm running in f(k)n^c, construct a kernelization.
   This is the constructive proof that FPT implies polynomial kernel
   (when f(k) is polynomial). */
typedef struct {
    int    (*fpt_algorithm)(void* instance, int k); /* returns n' */
    long long f_value;       /* f(k) for this instance                   */
    int    exponent;         /* c in n^c                                  */
    bool   kernel_exists;    /* does a kernelization exist?              */
} KernelEquivalence;

KernelEquivalence* ke_analyze_fpt(long long (*f)(int), int k, int n);
void ke_free(KernelEquivalence* ke);
void ke_print(const KernelEquivalence* ke);

/* ---- L8: AND-Composition Framework ---- */
/* An AND-composition for a parameterized problem (L,k) maps t instances
   (x1,k),...,(xt,k) into one instance (x',k') such that:
     1. (x',k') in L iff all (xi,k) in L
     2. k' is polynomial in k + log t
     3. The mapping runs in poly(|x1|+...+|xt|) time

   If such AND-composition exists and L is NP-hard, then L has
   no polynomial kernel unless NP ⊆ coNP/poly. */

typedef struct {
    int     num_instances;     /* t — number of instances composed       */
    int     original_param;    /* k of each instance                      */
    int     composed_param;    /* k' of composed instance                 */
    bool    is_and_composition;
    bool    is_or_composition;
    bool    implies_no_poly_kernel; /* if true, no poly kernel exists    */
} CompositionWitness;

/* Construct an AND-composition witness for a given problem */
CompositionWitness* cw_create(int t, int k, int kp, bool is_and);
void cw_free(CompositionWitness* cw);
void cw_print(const CompositionWitness* cw);
/* Check if composition witnesses non-existence of polynomial kernel */
bool cw_proves_lower_bound(const CompositionWitness* cw);

/* ---- L8: Cross-Composition ---- */
/* Cross-composition: maps instances of an NP-hard problem Q into
   equivalent instances of parameterized problem L.
   If Q is NP-hard and such cross-composition exists, L has no
   polynomial kernel (unless NP ⊆ coNP/poly). */

typedef struct {
    char*   source_problem;    /* NP-hard source problem (e.g., 3-SAT)     */
    char*   target_problem;    /* parameterized target problem              */
    int     target_param;      /* k of composed instance                    */
    bool    polynomial_kernel_impossible;
} CrossComposition;

CrossComposition* cc_create(const char* source, const char* target, int k);
void cc_free(CrossComposition* cc);
void cc_print(const CrossComposition* cc);
bool cc_implies_no_kernel(const CrossComposition* cc);

/* ---- L8: Known Kernelization Lower Bounds ---- */
/* For each problem, returns true if it is known to have no
   polynomial kernel (assuming NP not in coNP/poly). */
bool kernel_lb_path_no_poly_kernel(void);
bool kernel_lb_cycle_no_poly_kernel(void);
bool kernel_lb_dominating_set_general(void);
bool kernel_lb_hitting_set_large_d(void);
bool kernel_lb_and_composition(const char* problem);
void kernel_lb_print_known_results(void);

/* ---- L4: Kernel Size Upper Bounds ---- */
/* Compute theoretical upper bounds for specific problems. */
typedef struct {
    char*   problem_name;
    int     kernel_vertices;    /* upper bound on |V| in kernel             */
    int     kernel_edges;       /* upper bound on |E| in kernel             */
    int     exponent;           /* exponent c in O(k^c)                     */
    bool    is_tight;           /* is this bound known to be tight?         */
} KernelSizeBound;

KernelSizeBound* ksb_create(const char* name, int vert, int edges, int exp, bool tight);
void ksb_free(KernelSizeBound* ksb);
void ksb_print(const KernelSizeBound* ksb);

/* Pre-computed known bounds for canonical problems */
KernelSizeBound* ksb_get_vertex_cover_buss(void);    /* k^2 vertices      */
KernelSizeBound* ksb_get_vertex_cover_nt(void);      /* 2k vertices       */
KernelSizeBound* ksb_get_vertex_cover_crown(void);   /* 3k vertices       */
KernelSizeBound* ksb_get_hitting_set_d(void);        /* O(k^d) sets       */
KernelSizeBound* ksb_get_feedback_vertex_set(void);  /* O(k^2) vertices   */
KernelSizeBound* ksb_get_cluster_editing(void);      /* 2k vertices       */

/* ---- L2: Meta-Kernelization ---- */
/* A meta-kernelization is a kernelization that works for any problem
   expressible in a certain logic (e.g., MSO on bounded treewidth graphs). */
typedef struct {
    char*   logic;             /* Monadic Second-Order Logic on graphs     */
    int     treewidth_bound;   /* tw <= c * sqrt(k) for some c             */
    int     vertex_bound;      /* |V(kernel)| <= f(tw)                     */
    bool    applies_to_vertex_cover;
    bool    applies_to_dominating_set;
    bool    applies_to_feedback_vertex_set;
} MetaKernel;

MetaKernel* mk_create(const char* logic, int tw_bound);
void mk_free(MetaKernel* mk);
void mk_print(const MetaKernel* mk);
bool mk_applicable_to(const MetaKernel* mk, const char* problem);

#endif /* KERNEL_SIZE_BOUNDS_H */
