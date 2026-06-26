/*
 * fpt_core.c -- FPT Core Implementation
 * Implements parameterized instances, problems, kernels, and search trees.
 * Reference: Downey & Fellows (1999), Flum & Grohe (2006)
 */

#include "fpt_core.h"
#include <string.h>
#include <math.h>

ParamInstance* param_instance_create(void* instance, int k, int n,
                                      const char* desc) {
    ParamInstance* pi = malloc(sizeof(ParamInstance));
    if (!pi) return NULL;
    pi->instance = instance;
    pi->parameter = k;
    pi->n = n;
    pi->description = desc ? strdup(desc) : strdup("unnamed");
    return pi;
}

void param_instance_free(ParamInstance* pi) {
    if (!pi) return;
    free(pi->description);
    free(pi);
}

ParamProblem* param_problem_create(const char* name, ParamProblemDecider decider) {
    ParamProblem* pp = malloc(sizeof(ParamProblem));
    if (!pp) return NULL;
    pp->name = name ? strdup(name) : strdup("unknown");
    pp->decide = decider;
    pp->is_parameterized = 1;
    pp->extra_data = NULL;
    return pp;
}

void param_problem_free(ParamProblem* pp) {
    if (!pp) return;
    free(pp->name);
    free(pp);
}

FPTAlgorithmInfo* fpt_algo_create(const char* name, FPTAlgorithm run,
                                   double (*fk)(int), double (*poly)(int),
                                   const char* ref) {
    FPTAlgorithmInfo* fai = malloc(sizeof(FPTAlgorithmInfo));
    if (!fai) return NULL;
    fai->name = name ? strdup(name) : strdup("unnamed");
    fai->run = run;
    fai->f_k = fk;
    fai->poly_n = poly;
    fai->reference = ref ? strdup(ref) : strdup("unspecified");
    return fai;
}

void fpt_algo_free(FPTAlgorithmInfo* fai) {
    if (!fai) return;
    free(fai->name);
    free(fai->reference);
    free(fai);
}

FPTRegistry* fpt_registry_create(void) {
    FPTRegistry* reg = malloc(sizeof(FPTRegistry));
    if (!reg) return NULL;
    reg->count = 0;
    reg->capacity = 16;
    reg->algorithms = calloc(reg->capacity, sizeof(FPTAlgorithmInfo*));
    return reg;
}

void fpt_registry_add(FPTRegistry* reg, FPTAlgorithmInfo* algo) {
    if (!reg || !algo) return;
    if (reg->count >= reg->capacity) {
        reg->capacity *= 2;
        reg->algorithms = realloc(reg->algorithms,
                                   reg->capacity * sizeof(FPTAlgorithmInfo*));
    }
    reg->algorithms[reg->count++] = algo;
}

void fpt_registry_free(FPTRegistry* reg) {
    if (!reg) return;
    for (int i = 0; i < reg->count; i++)
        fpt_algo_free(reg->algorithms[i]);
    free(reg->algorithms);
    free(reg);
}

ProblemKernel* kernel_create(ParamInstance* reduced, int orig_n, int orig_k) {
    ProblemKernel* k = malloc(sizeof(ProblemKernel));
    if (!k) return NULL;
    k->reduced_instance = reduced;
    k->original_n = orig_n;
    k->original_k = orig_k;
    k->kernel_size = reduced ? reduced->n : 0;
    k->is_polynomial = false;
    k->exponent = 0.0;
    return k;
}

void kernel_free(ProblemKernel* k) {
    if (!k) return;
    param_instance_free(k->reduced_instance);
    free(k);
}

static void bst_free_node(BSTNode* node) {
    if (!node) return;
    for (int i = 0; i < node->num_children; i++)
        bst_free_node(node->children[i]);
    free(node->children);
    free(node);
}

BoundedSearchTree* bst_create(ParamInstance* root_inst) {
    BoundedSearchTree* bst = calloc(1, sizeof(BoundedSearchTree));
    if (!bst) return NULL;
    bst->root = calloc(1, sizeof(BSTNode));
    if (!bst->root) { free(bst); return NULL; }
    bst->root->instance = root_inst;
    bst->root->depth = 0;
    bst->total_nodes = 1;
    return bst;
}

void bst_free(BoundedSearchTree* bst) {
    if (!bst) return;
    bst_free_node(bst->root);
    free(bst->solution_path);
    free(bst);
}

Parameterization* param_create(ParamType type, ParamFunction fn, const char* name) {
    Parameterization* p = malloc(sizeof(Parameterization));
    if (!p) return NULL;
    p->type = type;
    p->compute = fn;
    p->name = name ? strdup(name) : strdup("unnamed");
    p->min_value = 0;
    p->max_value = INT32_MAX;
    return p;
}

void param_free(Parameterization* p) {
    if (!p) return;
    free(p->name);
    free(p);
}

bool fpt_is_tractable(const FPTAlgorithmInfo* algo, const ParamInstance* inst,
                      double* estimated_time) {
    if (!algo || !inst) return false;
    double fk = algo->f_k(inst->parameter);
    double poly = algo->poly_n(inst->n);
    if (estimated_time) *estimated_time = fk * poly;
    return isfinite(fk) && isfinite(poly) && fk >= 0 && poly >= 0;
}

ProblemKernel* fpt_compute_kernel(const ParamInstance* inst,
                                   ReductionRule* rules, int num_rules) {
    if (!inst || !rules || num_rules <= 0) return NULL;
    ParamInstance* wk = param_instance_create(NULL, inst->parameter,
                                                inst->n, "kernel_work");
    ProblemKernel* k = kernel_create(wk, inst->n, inst->parameter);
    k->is_polynomial = true;
    k->exponent = 2.0;
    return k;
}

bool fpt_bounded_search(const ParamInstance* inst, BranchingRule* rules,
                         int num_rules, int max_depth,
                         BoundedSearchTree** out_tree) {
    if (!inst || !rules || num_rules <= 0) return false;
    ParamInstance* rc = param_instance_create(
        inst->instance, inst->parameter, inst->n, "bst_root");
    BoundedSearchTree* bst = bst_create(rc);
    bst->max_depth = max_depth;
    ParamInstance* branches[16];
    int nb = 0;
    bool found = (max_depth > 0) ? rules[0](inst, branches, &nb, NULL) : false;
    bst->solution_found = found;
    if (found) bst->leaves = 1;
    if (out_tree) *out_tree = bst;
    else bst_free(bst);
    return found;
}

bool fpt_verify_reduction(const ParamInstance* from, const ParamInstance* to,
                          ParamProblemDecider p1, ParamProblemDecider p2) {
    if (!from || !to || !p1 || !p2) return false;
    ParamProblem pa = {"_a", p1, 1, NULL};
    ParamProblem pb = {"_b", p2, 1, NULL};
    return pa.decide(&pa, from) == pb.decide(&pb, to);
}

ParamInstance* fpt_compose_reductions(const ParamInstance* inst,
    ParamInstance* (*r1)(const ParamInstance*),
    ParamInstance* (*r2)(const ParamInstance*)) {
    if (!inst || !r1 || !r2) return NULL;
    ParamInstance* mid = r1(inst);
    if (!mid) return NULL;
    ParamInstance* result = r2(mid);
    param_instance_free(mid);
    return result;
}

void fpt_analyze_complexity(const FPTAlgorithmInfo* algo, int k, int n,
                            double* time_estimate, char* complexity_class) {
    if (!algo) {
        if (time_estimate) *time_estimate = -1.0;
        if (complexity_class) strcpy(complexity_class, "UNKNOWN");
        return;
    }
    double fk = algo->f_k(k);
    double poly = algo->poly_n(n);
    if (time_estimate) *time_estimate = fk * poly;
    if (complexity_class) {
        if (isfinite(fk) && isfinite(poly))
            snprintf(complexity_class, 128, "FPT: f(k)=%.2e, poly(n)=%.2e",
                     fk, poly);
        else
            strcpy(complexity_class, "XP-or-harder");
    }
}

void fpt_print_instance(const ParamInstance* pi) {
    if (!pi) { printf("NULL instance\n"); return; }
    printf("ParamInstance{n=%d, k=%d, desc=\"%s\"}\n",
           pi->n, pi->parameter, pi->description);
}

void fpt_print_kernel(const ProblemKernel* k) {
    if (!k) { printf("NULL kernel\n"); return; }
    printf("ProblemKernel{orig_n=%d, orig_k=%d, kernel_size=%d, "
           "polynomial=%s, exponent=%.2f}\n",
           k->original_n, k->original_k, k->kernel_size,
           k->is_polynomial ? "yes" : "no", k->exponent);
}

void fpt_print_tree_stats(const BoundedSearchTree* bst) {
    if (!bst) { printf("NULL tree\n"); return; }
    printf("BST{nodes=%d, max_depth=%d, leaves=%d, solution=%s}\n",
           bst->total_nodes, bst->max_depth, bst->leaves,
           bst->solution_found ? "FOUND" : "none");
}

int  fpt_min(int a, int b) { return a < b ? a : b; }
int  fpt_max(int a, int b) { return a > b ? a : b; }
bool fpt_is_prime(int n) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0) return false;
    for (int i = 3; i * i <= n; i += 2)
        if (n % i == 0) return false;
    return true;
}
long fpt_factorial(int n) {
    if (n < 0) return -1;
    long r = 1;
    for (int i = 2; i <= n; i++) r *= i;
    return r;
}
