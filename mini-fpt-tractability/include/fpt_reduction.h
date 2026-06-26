/*
 * fpt_reduction.h — Parameterized Reductions (L2, L4)
 *
 * Defines the formal framework for FPT-reductions between parameterized
 * problems. An FPT-reduction from (L,kappa) to (L-prime,kappa-prime) is:
 *   1. (x,k) in L  iff  (x-prime,k-prime) in L-prime
 *   2. k-prime <= g(k) for computable g
 *   3. Reduction runs in time f(k) * |x|^O(1)
 *
 * Reference: Downey & Fellows Section 2.1
 */
#ifndef FPT_REDUCTION_H
#define FPT_REDUCTION_H

#include "fpt_tractability.h"

typedef struct {
    char* name;
    char* reference;
    int   (*target_param_fn)(int k);
    double (*time_fk)(int k);
    double (*time_poly)(int n);
} ReductionInfo;

typedef struct ParamReduction ParamReduction;
typedef ParamInstance* (*ReductionExecute)(const ParamInstance* src);
typedef bool           (*ReductionVerify)(const ParamInstance* src, const ParamInstance* tgt);

struct ParamReduction {
    ReductionInfo    info;
    ReductionExecute execute;
    ReductionVerify  verify;
};

ParamReduction* pr_create_is_to_vc(void);
ParamReduction* pr_create_clique_to_is(void);
ParamReduction* pr_create_ds_to_sc(void);
ParamReduction* pr_create_hs_to_ds(void);
ParamReduction* pr_create_fvs_to_vc(void);

ParamInstance* pr_execute(const ParamReduction* r, const ParamInstance* src);
bool           pr_verify(const ParamReduction* r, const ParamInstance* src,
                         const ParamInstance* tgt);
void           pr_print(const ParamReduction* r);
void           pr_free(ParamReduction* r);
ParamReduction* pr_compose(const ParamReduction* r1, const ParamReduction* r2);
bool           pr_are_fpt_equivalent(const ParamReduction* r_ab,
                                      const ParamReduction* r_ba);

#endif
