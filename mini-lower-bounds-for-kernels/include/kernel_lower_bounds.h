#ifndef KERNEL_LOWER_BOUNDS_H
#define KERNEL_LOWER_BOUNDS_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/*------------------------------------------------------------------------------
 * L1: Core Definitions — Kernelization, Kernel Lower Bounds
 *------------------------------------------------------------------------------
 * Reference: Bodlaender et al. (2009) "On problems without polynomial kernels"
 *            J. Comput. Syst. Sci. 75(8):423-434
 *
 * A kernelization algorithm for a parameterized problem (Q,kappa) is a
 * polynomial-time algorithm that maps (x,k) to (x',k') such that:
 *   1. (x,k) in Q iff (x',k') in Q
 *   2. |x'| <= f(k) and k' <= f(k) for some computable f
 *
 * If f is polynomial, we have a polynomial kernel.
 *
 * A kernel lower bound proves that no polynomial kernel exists under
 * standard complexity assumptions (typically NP not subset of coNP/poly).
 *---------------------------------------------------------------------------*/

/*---- Kernel bound record: stores known upper/lower bounds for a problem ----*/
typedef struct {
    char*   problem_name;          /* canonical name (e.g. "k-CLIQUE")        */
    int     n;                     /* input size                               */
    int     k;                     /* parameter value                          */
    int     kernel_size_upper;     /* best known upper bound (0 = none)        */
    int     kernel_size_lower;     /* proven lower bound (0 = none)            */
    bool    has_polynomial_kernel; /* true = poly kernel exists                */
    bool    lower_bound_conditional;/* true = lower bound is conditional       */
    char*   evidence;              /* citation / theorem reference             */
    char*   implied_by;            /* what assumption proves the lower bound   */
} KernelBound;

/*---- Composition type: distinguishes OR vs AND vs Cross ----*/
typedef enum {
    COMPOSE_OR,          /* YES if ANY instance is YES                        */
    COMPOSE_AND,         /* YES if ALL instances are YES                      */
    COMPOSE_CROSS,       /* cross-composition from unparameterized problem     */
    COMPOSE_PORTMANTEAU  /* polytime AND + parameter poly(log t)              */
} CompositionKind;

/*---- A composition proof: maps t instances to one parameter-bound instance --*/
typedef struct {
    CompositionKind kind;
    char*  source_problem;        /* problem being composed                    */
    char*  target_problem;        /* problem receiving the composition         */
    int    num_instances;         /* t: number of instances composed           */
    int    input_instance_size;   /* max |x_i|                                 */
    int    input_parameter;       /* max k_i                                   */
    int    output_parameter;      /* k_tot after composition                   */
    double param_growth_logt;     /* coefficient on log t term in k_tot        */
    bool   is_valid;              /* verification status                       */
    char*  construction_method;   /* description of the composition            */
} CompositionProof;

/*---- Instance group: used to represent t problem instances ----*/
typedef struct {
    int     count;                /* number of instances                       */
    char**  encodings;            /* string encodings of each instance         */
    int*    parameters;           /* parameter value for each                  */
    bool*   solutions;            /* YES/NO answer for each (oracle)           */
    int     max_parameter;        /* max_i k_i                                */
    int     total_input_size;     /* sum of |x_i|                              */
} InstanceGroup;

/*============================================================================
 * API: KernelBound — basic lifecycle
 *==========================================================================*/
KernelBound* kb_create(const char* name, int n, int k);
void         kb_free(KernelBound* b);
void         kb_print(const KernelBound* b);
void         kb_set_evidence(KernelBound* b, const char* evidence,
                             const char* implied_by);
bool         kb_is_poly_kernel_possible(const KernelBound* b);
int          kb_kernel_size_gap(const KernelBound* b);

/*============================================================================
 * API: CompositionProof — construction and verification
 *==========================================================================*/
CompositionProof* cp_create(CompositionKind kind,
                             const char* source, const char* target,
                             int num_instances);
void              cp_free(CompositionProof* cp);
void              cp_print(const CompositionProof* cp);
bool              cp_verify(const CompositionProof* cp);

/* Verify that a composition satisfies: k_tot <= poly(max k_i + log t)       */
bool              cp_param_bound_satisfied(const CompositionProof* cp);

/*============================================================================
 * API: InstanceGroup — batch instance management
 *==========================================================================*/
InstanceGroup* ig_create(int count);
void           ig_free(InstanceGroup* g);
void           ig_set_instance(InstanceGroup* g, int idx,
                               const char* encoding, int param, bool sol);
bool           ig_all_yes(const InstanceGroup* g);
bool           ig_any_yes(const InstanceGroup* g);
int            ig_count_yes(const InstanceGroup* g);

/*============================================================================
 * API: Lower Bound Queries
 *==========================================================================*/
bool kb_no_polynomial_kernel(const char* problem, int k);
bool kb_or_distillation_implies_collapse(const char* problem);
bool kb_and_distillation_implies_collapse(const char* problem);

/*============================================================================
 * API: Composition Methods (building/proving lower bounds)
 *==========================================================================*/
bool kb_or_composition(const KernelBound** instances, int count);
bool kb_and_composition(const KernelBound** instances, int count);
bool kb_cross_composition(const KernelBound** instances, int count,
                           const char* target_problem);
bool kb_compose_disjoint_union(const KernelBound** instances, int count,
                                int* out_param);
bool kb_compose_cartesian_product(const KernelBound** instances, int count,
                                   int* out_param);

/*============================================================================
 * API: Reporting
 *==========================================================================*/
void kb_print_lower_bound_methods(void);
void kb_print_known_bounds(void);
void kb_print_composition_theorems(void);
void kb_print_conditional_hierarchy(void);

/*============================================================================
 * API: Kernel size calculations
 *==========================================================================*/
int  kb_vertex_cover_kernel_size(int n, int k);
int  kb_fvs_kernel_size_upper(int n, int k);
int  kb_cycle_kernel_size_upper(int n, int k);
bool kb_has_known_poly_kernel(const char* problem);
int  kb_min_kernel_size_for_instance(int n, int k);

#endif /* KERNEL_LOWER_BOUNDS_H */