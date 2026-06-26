#ifndef KERNEL_SIZE_BOUND_H
#define KERNEL_SIZE_BOUND_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

/*------------------------------------------------------------------------------
 * L5: Kernel Size Bound Computations
 * L6: Known Bounds for Canonical Parameterized Problems
 * L8: Dell-van Melkebeek (2014) Tight Lower Bounds
 *------------------------------------------------------------------------------
 * Reference: Dell & van Melkebeek (2014) "Satisfiability allows no
 *   nontrivial sparsification unless the polynomial-time hierarchy collapses",
 *   J. ACM 61(4):23:1-23:27
 *
 * Kernel size bounds fall into two categories:
 *   1. UPPER bounds: constructive kernelization algorithms (e.g. 2k for VC)
 *   2. LOWER bounds: conditional proof that no poly kernel exists
 *
 * The tight bound framework (Dell-van Melkebeek) connects SETH to
 * specific kernel size thresholds (e.g., d-CNF-SAT can't have O(n^{d-ε})
 * kernel under SETH).
 *---------------------------------------------------------------------------*/

/*---- Kernel size bound record: one known bound ----*/
typedef struct {
    char*   problem;               /* parameterized problem name             */
    int     parameter_k;           /* parameter value context                */
    long    upper_bound_size;      /* best known kernel size upper bound     */
    long    lower_bound_size;      /* proven lower bound (conditional)       */
    bool    upper_is_polynomial;   /* upper bound is poly(k)                 */
    bool    lower_is_polynomial;   /* lower bound is poly(k)                 */
    bool    lower_is_tight;        /* upper == lower (tight bound)           */
    char*   upper_citation;        /* reference for upper bound              */
    char*   lower_citation;        /* reference for lower bound              */
    char*   lower_assumption;      /* complexity assumption for lower bound  */
} KernelSizeRecord;

/*---- Known kernel bounds database ----*/
typedef struct {
    int              count;
    KernelSizeRecord** records;
} KernelSizeDatabase;

/*---- Compression type ----*/
typedef enum {
    COMPRESS_POLYNOMIAL,   /* compress to size poly(k) */
    COMPRESS_LINEAR,       /* compress to size O(k)     */
    COMPRESS_QUADRATIC,    /* compress to size O(k²)    */
    COMPRESS_EXPONENTIAL,  /* compress to size 2^k      */
    COMPRESS_NONE          /* no compression possible   */
} CompressionType;

/*---- A sparsification lower bound ----*/
typedef struct {
    char*   problem;
    int     n;                     /* input size                             */
    double  sparsity_threshold;    /* cannot sparsify below n^{d-ε}         */
    int     exponent_d;            /* d in the threshold                    */
    char*   hardness_assumption;   /* SETH, ETH, etc.                       */
} SparsificationBound;

/*============================================================================
 * API: KernelSizeRecord lifecycle
 *==========================================================================*/
KernelSizeRecord* ksr_create(const char* problem, int k_context);
void              ksr_free(KernelSizeRecord* r);
void              ksr_print(const KernelSizeRecord* r);
long              ksr_gap(const KernelSizeRecord* r);
bool              ksr_is_poly_kernel_possible(const KernelSizeRecord* r);

/*============================================================================
 * API: KernelSizeDatabase
 *==========================================================================*/
KernelSizeDatabase* ksd_create(void);
void                ksd_free(KernelSizeDatabase* db);
void                ksd_add(KernelSizeDatabase* db, KernelSizeRecord* r);
void                ksd_print_all(const KernelSizeDatabase* db);
int                 ksd_count_poly_kernels(const KernelSizeDatabase* db);
int                 ksd_count_no_poly_kernels(const KernelSizeDatabase* db);
KernelSizeRecord*   ksd_lookup(const KernelSizeDatabase* db,
                                const char* problem);

/*============================================================================
 * API: Known Kernel Size Computations
 *==========================================================================*/

/* Vertex Cover: 2k kernel (Nemhauser-Trotter 1975)                   */
long ksb_vertex_cover_size(int n, int k);

/* Feedback Vertex Set: O(k²) kernel (Thomassé 2010)                  */
long ksb_feedback_vertex_set_size(int n, int k);

/* k-Cycle: O(k² log k) kernel                                        */
long ksb_cycle_size(int n, int k);

/* Cluster Editing: O(k²) kernel (Guo 2009)                           */
long ksb_cluster_editing_size(int n, int k);

/* Maximum Leaf Spanning Tree: 3.75k kernel (Estivill-Castro et al.) */
long ksb_max_leaf_spanning_tree_size(int n, int k);

/* d-Hitting Set: O(k^{d-1}) kernel                                   */
long ksb_d_hitting_set_size(int n, int k, int d);

/*============================================================================
 * API: Dell-van Melkebeek (2014) Sparsification Lower Bounds
 *==========================================================================*/

/* d-CNF-SAT sparsification bound: cannot compress to O(n^{d-ε})
 * under SETH. Returns the threshold exponent.                        */
double ksb_dcnf_sat_sparsification_bound(int d);

/* Checks if a given compression size violates the SETH barrier       */
bool   ksb_violates_seth_barrier(int n, int compressed_n, int d);

/* k-PATH: no O(k^{2-ε}) kernel under SETH                           */
bool   ksb_kpath_seth_lower_bound(int k, long proposed_kernel_size);

/* k-CLIQUE: no poly kernel (requires cross-composition proof)        */
bool   ksb_clique_no_poly_kernel(int k);

/*============================================================================
 * API: Positive Kernel Existence
 *==========================================================================*/

/* Checks if a problem is known to have a polynomial kernel.
 * Returns true and sets the reference in out_ref.                    */
bool   ksb_has_poly_kernel(const char* problem, char** out_ref);

/* Returns the best known kernel size function description            */
char*  ksb_best_kernel_size_formula(const char* problem);

/*============================================================================
 * API: Kernel Lower Bound Summary
 *==========================================================================*/

/* Populates a KernelSizeDatabase with all known bounds              */
void   ksb_populate_known_bounds(KernelSizeDatabase* db);

/* Prints the full known kernel bounds table                         */
void   ksb_print_comprehensive_table(void);

/*============================================================================
 * API: Compression Theory
 * (Dell-van Melkebeek 2014 and related)                                      */

/* AND-compression: n instances of size s → 1 instance of size s'·poly(log n)
 * Returns whether such compression is possible under ETH/SETH       */
bool   ksb_and_compression_possible(int n, int instance_size,
                                     int target_size,
                                     const char* problem_class);

/* OR-compression (distillation): n instances → 1 instance
 * Returns feasibility under standard assumptions                    */
bool   ksb_or_compression_possible(int n, int instance_size,
                                    int target_size,
                                    const char* problem_class);

#endif /* KERNEL_SIZE_BOUND_H */
