#ifndef FPT_CORE_H
#define FPT_CORE_H
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    void*   instance;
    int     parameter;
    int     n;
    char*   description;
} ParamInstance;

typedef struct ParamProblem ParamProblem;
typedef bool (*ParamProblemDecider)(const ParamProblem* p, const ParamInstance* inst);
struct ParamProblem {
    char*              name;
    ParamProblemDecider decide;
    int                is_parameterized;
    void*              extra_data;
};

typedef bool (*FPTAlgorithm)(const ParamInstance* inst, void* aux);
typedef struct {
    char*        name;
    FPTAlgorithm run;
    double       (*f_k)(int k);
    double       (*poly_n)(int n);
    char*        reference;
} FPTAlgorithmInfo;

typedef int (*ParamFunction)(const void* instance);
typedef enum {
    PARAM_SOLUTION_SIZE, PARAM_STRUCTURAL_WIDTH, PARAM_ABOVE_GUARANTEE,
    PARAM_BELOW_GUARANTEE, PARAM_DUAL, PARAM_INSTANCE_SIZE,
    PARAM_COMBINED, PARAM_CUSTOM
} ParamType;
typedef struct {
    ParamType type; ParamFunction compute; char* name;
    int min_value; int max_value;
} Parameterization;

typedef struct {
    ParamInstance* reduced_instance;
    int original_n, original_k, kernel_size;
    bool is_polynomial; double exponent;
} ProblemKernel;

typedef struct BSTNode BSTNode;
struct BSTNode {
    ParamInstance* instance;
    BSTNode** children;
    int num_children, depth, branch_number;
    BSTNode* parent;
};
typedef struct {
    BSTNode* root; int max_depth, total_nodes, leaves;
    bool solution_found; BSTNode** solution_path; int solution_path_len;
} BoundedSearchTree;

typedef bool (*BranchingRule)(const ParamInstance*, ParamInstance**, int*, void*);
typedef bool (*ReductionRule)(ParamInstance*, int*, void*);

typedef struct {
    BranchingRule rule; int num_branches; double recursion_depth; char* description;
} BranchingRuleInfo;
typedef struct {
    ReductionRule rule; char* description; bool changes_parameter;
    int (*size_reduction)(int n, int k);
} ReductionRuleInfo;

typedef struct {
    FPTAlgorithmInfo** algorithms; int count; int capacity;
} FPTRegistry;

ParamInstance* param_instance_create(void* instance, int k, int n, const char* desc);
void param_instance_free(ParamInstance* pi);
ParamProblem* param_problem_create(const char* name, ParamProblemDecider decider);
void param_problem_free(ParamProblem* pp);
FPTAlgorithmInfo* fpt_algo_create(const char* name, FPTAlgorithm run,
    double (*fk)(int), double (*poly)(int), const char* ref);
void fpt_algo_free(FPTAlgorithmInfo* fai);
FPTRegistry* fpt_registry_create(void);
void fpt_registry_add(FPTRegistry* reg, FPTAlgorithmInfo* algo);
void fpt_registry_free(FPTRegistry* reg);
ProblemKernel* kernel_create(ParamInstance* reduced, int orig_n, int orig_k);
void kernel_free(ProblemKernel* k);
BoundedSearchTree* bst_create(ParamInstance* root_inst);
void bst_free(BoundedSearchTree* bst);
Parameterization* param_create(ParamType type, ParamFunction fn, const char* name);
void param_free(Parameterization* p);
bool fpt_is_tractable(const FPTAlgorithmInfo* algo, const ParamInstance* inst,
    double* estimated_time);
ProblemKernel* fpt_compute_kernel(const ParamInstance* inst,
    ReductionRule* rules, int num_rules);
bool fpt_bounded_search(const ParamInstance* inst, BranchingRule* rules,
    int num_rules, int max_depth, BoundedSearchTree** out_tree);
bool fpt_verify_reduction(const ParamInstance* from, const ParamInstance* to,
    ParamProblemDecider p1, ParamProblemDecider p2);
ParamInstance* fpt_compose_reductions(const ParamInstance* inst,
    ParamInstance* (*r1)(const ParamInstance*), ParamInstance* (*r2)(const ParamInstance*));
void fpt_analyze_complexity(const FPTAlgorithmInfo* algo, int k, int n,
    double* time_estimate, char* complexity_class);
void fpt_print_instance(const ParamInstance* pi);
void fpt_print_kernel(const ProblemKernel* k);
void fpt_print_tree_stats(const BoundedSearchTree* bst);
int fpt_min(int a, int b);
int fpt_max(int a, int b);
bool fpt_is_prime(int n);
long fpt_factorial(int n);
#endif
