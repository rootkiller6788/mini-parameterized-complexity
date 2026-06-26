#ifndef PARAMETERIZED_PROBLEM_H
#define PARAMETERIZED_PROBLEM_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/*------------------------------------------------------------------------------
 * L1: Parameterized Problem Definitions
 * L2: FPT, Kernelization, Kernel Lower Bounds
 *------------------------------------------------------------------------------
 * Reference: Downey & Fellows (1999) "Parameterized Complexity"
 *            Flum & Grohe (2006) "Parameterized Complexity Theory"
 *
 * A parameterized problem is a pair (Q, kappa) where:
 *   Q ⊆ Σ* is a classical decision problem
 *   κ: Σ* → N is a polynomial-time computable parameterization
 *
 * A parameterized problem is Fixed-Parameter Tractable (FPT) if there exists
 * an algorithm solving it in time f(k) · |x|^O(1) for some computable f.
 *
 * A kernelization is a polynomial-time algorithm that reduces (x,k) to (x',k')
 * where |x'|, k' ≤ g(k) and (x,k) ∈ Q iff (x',k') ∈ Q.
 *---------------------------------------------------------------------------*/

/*---- Parameterization function: maps instance to natural number ----*/
typedef int (*ParameterFunc)(const char* instance_encoding, int n);

/*---- Decision oracle: 1 = YES, 0 = NO ----*/
typedef bool (*DecisionFunc)(const char* instance_encoding, int n, int k);

/*---- A parameterized problem: language Q + parameter function kappa ----*/
typedef struct {
    char*   name;                  /* e.g. "k-CLIQUE", "k-VERTEX-COVER"       */
    char*   description;           /* natural-language description             */
    int     alphabet_size;         /* |Σ| (typically 2)                       */
    bool    is_FPT;                /* known to be in FPT?                     */
    bool    is_W1_hard;            /* known W[1]-hard?                        */
    bool    has_poly_kernel;       /* admits polynomial kernel?               */
    char*   kernel_upper_bound_ref;/* citation for poly kernel if exists      */
    char*   kernel_lower_bound_ref;/* citation for lower bound if proven      */
    ParameterFunc  kappa;          /* parameterization function                */
    DecisionFunc   decider;        /* (hypothetical) decision procedure       */
} ParameterizedProblem;

/*---- Kernelization result: output of a kernelization algorithm ----*/
typedef struct {
    char*   kernel_encoding;       /* reduced instance string                  */
    int     kernel_n;              /* size of kernel instance                  */
    int     kernel_k;              /* parameter of kernel instance             */
    bool    original_answer;       /* preserved YES/NO answer                  */
    double  reduction_ratio;       /* compression achieved                     */
} KernelResult;

/*---- FPT-reduction: from problem A to B ----*/
typedef struct {
    ParameterizedProblem* source;
    ParameterizedProblem* target;
    int     (*transform)(const char* x, int k, char** out_x, int* out_kp);
    double  param_bound;           /* k' ≤ g(k) for some computable g         */
    bool    is_preserving_kernel;  /* reduction preserves kernel existence?    */
} FPTReduction;

/*---- Distillation: t instances -> 1 instance ----*/
typedef struct {
    int     t;                     /* number of input instances                */
    int     input_k;               /* parameter bound for inputs              */
    int     output_k;              /* parameter of output                      */
    bool    is_or_distillation;    /* true = OR, false = AND                   */
    char*   (*construct)(const char** inputs, int t, int k_bound);
} Distillation;

/*============================================================================
 * API: ParameterizedProblem lifecycle
 *==========================================================================*/
ParameterizedProblem* pp_create(const char* name);
void                  pp_free(ParameterizedProblem* p);
void                  pp_print(const ParameterizedProblem* p);
void                  pp_set_parameter_func(ParameterizedProblem* p,
                                             ParameterFunc f);
void                  pp_set_decider(ParameterizedProblem* p, DecisionFunc f);
bool                  pp_is_kernelizable(const ParameterizedProblem* p);
int                   pp_default_parameter(const char* enc, int n);

/*============================================================================
 * API: KernelResult
 *==========================================================================*/
KernelResult* kr_create(void);
void          kr_free(KernelResult* r);
void          kr_print(const KernelResult* r);
bool          kr_valid(const KernelResult* r, int original_k);

/*============================================================================
 * API: FPTReduction
 *==========================================================================*/
FPTReduction* fptr_create(ParameterizedProblem* src,
                           ParameterizedProblem* tgt);
void          fptr_free(FPTReduction* r);
void          fptr_print(const FPTReduction* r);
bool          fptr_apply(const FPTReduction* r, const char* x, int k,
                          char** out_x, int* out_k);
bool          fptr_is_poly_kernel_preserving(const FPTReduction* r);

/*============================================================================
 * API: Distillation
 *==========================================================================*/
Distillation* dist_create(int t, int input_k, bool is_or);
void          dist_free(Distillation* d);
void          dist_print(const Distillation* d);
bool          dist_is_polynomial(const Distillation* d);

/*============================================================================
 * API: Standard parameterizations
 *==========================================================================*/
int  par_by_k(const char* enc, int n);
int  par_by_log_n(const char* enc, int n);
int  par_by_treewidth(const char* enc, int n);
int  par_by_solution_size(const char* enc, int n);

/*============================================================================
 * API: FPT classification
 *==========================================================================*/
bool fpt_implies_kernel_existence(const ParameterizedProblem* p);
bool w1_hard_prevents_poly_kernel(const ParameterizedProblem* p);
int  fpt_brute_force_bound(int n, int k);

#endif /* PARAMETERIZED_PROBLEM_H */
