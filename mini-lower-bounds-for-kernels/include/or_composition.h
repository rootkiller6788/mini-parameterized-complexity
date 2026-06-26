#ifndef OR_COMPOSITION_H
#define OR_COMPOSITION_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "parameterized_problem.h"

/*------------------------------------------------------------------------------
 * L3: OR-Composition Framework
 * L4: Bodlaender et al. (2009) Theorem
 * L5: OR-Composition Constructions for Specific Problems
 *------------------------------------------------------------------------------
 * Reference: Bodlaender, Downey, Fellows, Hermelin (2009)
 *   "On problems without polynomial kernels"
 *
 * An OR-composition for a parameterized problem P takes t instances
 * (x₁,k₁), ..., (xₜ,kₜ) and produces in polynomial time a single
 * instance (y,k') such that:
 *   1. (y,k') ∈ P  ⇔  ∃i: (xᵢ,kᵢ) ∈ P  (OR property)
 *   2. k' ≤ poly(max kᵢ + log t)         (parameter bound)
 *
 * Theorem (Bodlaender et al. 2009): If an NP-hard parameterized problem
 * admits an OR-distillation algorithm, then NP ⊆ coNP/poly.
 *
 * Corollary: Under NP ⊈ coNP/poly, no NP-hard problem with an OR-composition
 * can have a polynomial kernel.
 *---------------------------------------------------------------------------*/

/*---- OR-composition descriptor: encodes a constructed composition ----*/
typedef struct {
    char*   problem_name;          /* parameterized problem                   */
    int     t;                     /* number of instances composed            */
    int     max_input_k;           /* max_i k_i                               */
    int     composed_k;            /* k' of output instance                   */
    int     composed_n;            /* n' of output instance                   */
    bool    or_property_holds;     /* verified: ∃i YES => composed YES        */
    bool    param_bound_holds;     /* verified: k' ≤ poly(max_k + log t)      */
    bool    polytime_constructible;/* verified: construction in poly time     */
    char*   construction_desc;     /* method description                      */
    double  poly_exponent;         /* exponent of polynomial on parameter     */
} ORComposition;

/*---- Instance encoding for OR-composition ----*/
typedef struct {
    int     id;                    /* instance index                          */
    int     n;                     /* input size                              */
    int     k;                     /* parameter                               */
    bool    is_yes;                /* ground truth                            */
    char*   encoding;              /* serialized instance                     */
} ORInstance;

/*---- Collection of instances to compose ----*/
typedef struct {
    int          count;
    ORInstance** instances;        /* array of pointers                       */
    int          max_k;
    int          total_n;
} ORInstanceSet;

/*============================================================================
 * API: ORComposition lifecycle
 *==========================================================================*/
ORComposition* orc_create(const char* problem, int t);
void           orc_free(ORComposition* c);
void           orc_print(const ORComposition* c);
bool           orc_verify(const ORComposition* c);

/*============================================================================
 * API: ORInstance + ORInstanceSet
 *==========================================================================*/
ORInstance*    ori_create(int id, int n, int k, bool is_yes, const char* enc);
void           ori_free(ORInstance* inst);
void           ori_print(const ORInstance* inst);
ORInstanceSet* oris_create(int count);
void           oris_free(ORInstanceSet* s);
void           oris_add(ORInstanceSet* s, ORInstance* inst);
int            oris_yes_count(const ORInstanceSet* s);
bool           oris_has_yes(const ORInstanceSet* s);

/*============================================================================
 * API: Core Theorem Implementation
 *==========================================================================*/

/* Bodlaender et al. (2009): OR-distillation => no poly kernel
 * Returns true if the given problem's OR-composition implies
 * no polynomial kernel exists (under NP ⊈ coNP/poly).
 *
 * Complexity: O(t²) where t = number of instances                   */
bool orc_implies_no_poly_kernel(const ORComposition* c);

/* Verifies the parameter bound condition:
 *   k' ≤ (max_k + log2(t) + 1)^d  for some constant d              */
bool orc_check_param_bound(const ORComposition* c, int degree);

/* Check if problem satisfies the Bodlaender-Yap OR-cross property  */
bool orc_bodlaender_yap_condition(const ORComposition* c);

/*============================================================================
 * API: Specific Problem OR-Compositions
 *==========================================================================*/

/* OR-composition for k-CLIQUE via disjoint union of graphs.
 * Graph (V₁,E₁) and (V₂,E₂) → (V₁⊎V₂, E₁∪E₂).
 * Parameter: k stays the same (union has clique size k iff one graph does).
 * Returns composed k value.                                         */
int  orc_clique_disjoint_union(int n1, int k1, int n2, int k2,
                                int* out_composed_n, int* out_composed_k);

/* OR-composition for k-PATH via endpoint connection.
 * Connect end of path1 to start of path2 ⇒ if either has k-path,
 * composed graph has (something). Actually uses disjoint union + k. */
int  orc_path_or_composition(int n1, int k1, int n2, int k2,
                              int* out_composed_n, int* out_composed_k);

/* OR-composition for k-SET-COVER by taking union of element sets   */
int  orc_setcover_union(int universe1, int k1, int universe2, int k2,
                         int* out_universe, int* out_k);

/* Validates an OR-composition: checks OR property + parameter bound */
bool orc_validate_construction(const ORComposition* c,
                                const ORInstanceSet* instances,
                                const char* composed_enc,
                                int composed_n, int composed_k,
                                DecisionFunc oracle);

/*============================================================================
 * API: Distillation Framework
 *==========================================================================*/

/* OR-distillation: a polynomial-time algorithm that given t instances
 * of an NP problem (unparameterized), outputs an equivalent single
 * instance whose size is bounded by poly(log t, max|xᵢ|).
 *
 * This is IMPOSSIBLE for NP-hard problems unless NP ⊆ coNP/poly.
 *
 * This function checks whether a hypothetical distillation would
 * violate the Bodlaender-Fortnow-Santhanam barrier.                  */
bool orc_distillation_violation_check(int t, int max_input_size,
                                       int output_size,
                                       bool problem_is_np_hard);

/* Prints the full Bodlaender et al. (2009) theorem statement        */
void orc_print_theorem(void);

/* Prints the proof sketch of the OR-composition theorem             */
void orc_print_proof_sketch(void);

#endif /* OR_COMPOSITION_H */
