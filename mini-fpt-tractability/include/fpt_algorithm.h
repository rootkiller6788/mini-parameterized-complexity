/*
 * fpt_algorithm.h — FPT Algorithm Design Techniques (L5)
 *
 * Five fundamental FPT techniques:
 *   1. Bounded Search Trees  — branch on small structures, depth <= f(k)
 *   2. Kernelization         — reduce to equivalent instance of size g(k)
 *   3. Color-Coding          — randomized coloring + DP for path problems
 *   4. Iterative Compression — maintain solution of size k+1, compress to k
 *   5. Treewidth DP          — DP on tree decompositions
 *
 * Reference: Cygan et al. "Parameterized Algorithms" (2015) §2-5, §7
 */

#ifndef FPT_ALGORITHM_H
#define FPT_ALGORITHM_H

#include "fpt_reduction.h"
#include <time.h>

typedef enum {
    BST_STRATEGY_MIN_DEGREE,
    BST_STRATEGY_MAX_DEGREE,
    BST_STRATEGY_BFS,
    BST_STRATEGY_DFS,
    BST_STRATEGY_HEURISTIC
} BSTStrategy;

typedef struct {
    BoundedSearchTree* tree;
    BSTStrategy        strategy;
    int                explored_nodes;
    int                pruned_nodes;
    double             time_seconds;
} BSTSearchResult;

BSTSearchResult* bst_search_create(void);
void             bst_search_free(BSTSearchResult* r);
void             bst_search_print(const BSTSearchResult* r);
bool bst_vertex_cover_search(const ParamGraph* g, int k,
                              BSTStrategy strat, BSTSearchResult** result);

typedef enum {
    KERNEL_BUSS,
    KERNEL_NEMHAUSER_TROTTER,
    KERNEL_CROWN,
    KERNEL_SUNFLOWER,
    KERNEL_PROTRUSION,
    KERNEL_LP_RELAXATION
} KernelMethod;

typedef struct {
    ProblemKernel* kernel;
    KernelMethod   method;
    int            original_size;
    int            kernel_size;
    double         reduction_ratio;
    double         time_seconds;
    bool           is_polynomial;
    int            poly_exponent;
} KernelizationResult;

KernelizationResult* kernel_result_create(void);
void                 kernel_result_free(KernelizationResult* r);
void                 kernel_result_print(const KernelizationResult* r);

typedef struct {
    int*   colors;
    int    num_colors;
    int    n;
    long   seed;
} ColorCoding;

ColorCoding* cc_create(int n, int k, long seed);
void         cc_free(ColorCoding* cc);
void         cc_recolor(ColorCoding* cc);
bool         cc_is_colorful(const ColorCoding* cc, const int* vertices, int size);

typedef struct {
    int*  path;
    int   length;
    bool  found;
} ColoredPath;

bool cc_find_kpath(const ParamGraph* g, int k, long seed,
                    int num_trials, ColoredPath** result);

typedef struct {
    int   k;
    int   iteration;
    int*  current_solution;
    int   solution_size;
    bool  compressed;
} IterativeCompression;

IterativeCompression* ic_create(int k);
void                  ic_free(IterativeCompression* ic);
bool ic_compress_vertex_cover(const ParamGraph* g, int k,
                               VertexCoverSolution** result);
bool ic_compress_fvs(const ParamGraph* g, int k,
                      FeedbackVertexSetSolution** result);

typedef struct {
    int  k_max;
    double time_ms;
    bool is_practical;
    char recommended_algo[128];
} FPTFeasibility;

FPTFeasibility* fpt_feasibility_create(const char* problem, int k, int n,
                                        double time_limit_sec);
void            fpt_feasibility_free(FPTFeasibility* f);
void            fpt_feasibility_print(const FPTFeasibility* f);
void            fpt_print_runtime_table(void);

#endif
