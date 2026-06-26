#ifndef CROSS_COMPOSITION_H
#define CROSS_COMPOSITION_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

/*------------------------------------------------------------------------------
 * L3: Cross-Composition Framework
 * L4: Hermelin-Wu (2012) Theorem
 * L5: Cross-Composition Constructions
 *------------------------------------------------------------------------------
 * Reference: Bodlaender, Jansen, Kratsch (2014) "Kernelization lower bounds
 *   by cross-composition", SIAM J. Discrete Math. 28(1):277-305
 *            Hermelin & Wu (2012) "Weak compositions and their applications
 *   to polynomial lower bounds for kernelization"
 *
 * Cross-composition: from an unparameterized NP-hard problem A to a
 * parameterized problem B. Given t instances x₁,...,xₜ of A, produce
 * in polynomial time an instance (y,k') of B such that:
 *   1. (y,k') ∈ B  ⇔  ∃i: xᵢ ∈ A   (OR-style)
 *   2. k' ≤ poly(max |xᵢ| + log t)  (parameter bound — may use |xᵢ|)
 *
 * If such a cross-composition exists and A is NP-hard, then B has
 * no polynomial kernel unless NP ⊆ coNP/poly.
 *---------------------------------------------------------------------------*/

/*---- Cross-composition descriptor ----*/
typedef struct {
    char*   source_problem;        /* unparameterized NP-hard problem A       */
    char*   target_problem;        /* parameterized problem B                 */
    int     t;                     /* number of instances of A                */
    int     max_input_size;        /* max |xᵢ| for i=1..t                    */
    int     output_param;          /* k' of composed B-instance               */
    int     output_size;           /* |y| of composed B-instance              */
    bool    correctness_holds;     /* OR-equivalence verified?                */
    bool    poly_time_constructible;/* verified construction?                */
    char*   construction_method;   /* description                             */
    char*   lower_bound_implication;/* implication statement                  */
} CrossComposition;

/*---- An unparameterized problem instance ----*/
typedef struct {
    int     id;
    char*   encoding;              /* string encoding of the instance         */
    int     size;                  /* |xᵢ| in bits                              */
    bool    is_yes;                /* oracle answer                           */
} UnparamInstance;

/*---- Collection of unparameterized instances ----*/
typedef struct {
    int              count;
    UnparamInstance** instances;
    int              max_size;
} UnparamInstanceSet;

/*============================================================================
 * API: CrossComposition lifecycle
 *==========================================================================*/
CrossComposition* cc_create(const char* source, const char* target, int t);
void              cc_free(CrossComposition* cc);
void              cc_print(const CrossComposition* cc);
bool              cc_verify(const CrossComposition* cc);

/*============================================================================
 * API: UnparamInstance + UnparamInstanceSet
 *==========================================================================*/
UnparamInstance*   ui_create(int id, const char* enc, int size, bool yes);
void               ui_free(UnparamInstance* inst);
void               ui_print(const UnparamInstance* inst);
UnparamInstanceSet* uis_create(int count);
void               uis_free(UnparamInstanceSet* s);
void               uis_add(UnparamInstanceSet* s, UnparamInstance* inst);
int                uis_yes_count(const UnparamInstanceSet* s);
bool               uis_has_yes(const UnparamInstanceSet* s);

/*============================================================================
 * API: Cross-Composition Theorems
 *==========================================================================*/

/* Hermelin-Wu (2012): If NP-hard problem A cross-composes to
 * parameterized problem B, then B has no polynomial kernel
 * unless NP ⊆ coNP/poly. Returns true if lower bound applies.      */
bool cc_implies_no_poly_kernel(const CrossComposition* cc);

/* Verifies parameter bound: k' ≤ poly(max|xᵢ| + log t)              */
bool cc_check_param_bound(const CrossComposition* cc, int poly_degree);

/*============================================================================
 * API: Specific Cross-Composition Constructions
 *==========================================================================*/

/* Cross-composition: 3-SAT → k-DOMINATING-SET
 * Given t 3-CNF formulas each with n vars and m clauses,
 * construct a graph G where:
 *   - G has a dominating set of size ≤ k iff at least one formula is SAT
 *   - k = O(sqrt(n·m·log t))                                        */
int  cc_sat_to_dominating_set(int num_vars, int num_clauses, int t,
                               int* out_graph_n, int* out_param_k);

/* Cross-composition: CLIQUE (unparameterized) → k-CLIQUE-DISJOINT-UNION
 * Given t graphs G₁,...,Gₜ, compose to one graph H and parameter k.
 * H has a k-clique iff some Gᵢ has a k-clique.                     */
int  cc_clique_to_kclique(int n_per_graph, int k, int t,
                           int* out_composed_n, int* out_composed_k);

/* Cross-composition: HITTING-SET (unparam) → k-DOMINATING-SET      */
int  cc_hittingset_to_dominatingset(int num_elements, int set_count,
                                     int hitting_bound_k, int t,
                                     int* out_vert_count, int* out_param);

/* Cross-composition: 3-COLORING → k-PATHWIDTH
 * (parameterized by pathwidth)                                      */
int  cc_3coloring_to_pathwidth(int n_vertices, int t,
                                int* out_graph_n, int* out_pathwidth);

/*============================================================================
 * API: Fortnow-Santhanam (2011) AND-Distillation
 *--------------------------------------------------------------------------
 * Fortnow & Santhanam (2011) "Infeasibility of instance compression
 * and succinct PCPs for NP", J. Comput. Syst. Sci. 77(1):91-106
 *
 * If an NP-complete problem admits AND-distillation (compress t
 * instances to one equivalent instance of size poly(n, log t)),
 * then the polynomial hierarchy collapses.                          */
bool cc_fortnow_santhanam_violation(int t, int instance_size,
                                      int compressed_size,
                                      bool problem_is_np_complete);

/* Prints the Hermelin-Wu (2012) theorem statement                   */
void cc_print_hermelin_wu_theorem(void);

/* Prints the Fortnow-Santhanam (2011) theorem statement             */
void cc_print_fortnow_santhanam_theorem(void);

/* Prints the full lower-bound implication chain                     */
void cc_print_implication_chain(void);

#endif /* CROSS_COMPOSITION_H */
