/*
 * fpt_parameterization.h — Parameterization Strategies & Structural Parameters
 *
 * Structural parameterizations (L2):
 *   - treewidth, pathwidth, vertex cover number
 *   - feedback vertex set number, clique-width, treedepth
 *   - modular-width, twin-cover
 *
 * Reference: Fellows, Jansen, Rosamond "Towards fully multivariate algorithmics"
 */

#ifndef FPT_PARAMETERIZATION_H
#define FPT_PARAMETERIZATION_H

#include "fpt_tractability.h"

typedef enum {
    STRUCT_TREEWIDTH,
    STRUCT_PATHWIDTH,
    STRUCT_VERTEX_COVER_NUM,
    STRUCT_FEEDBACK_VERTEX_SET_NUM,
    STRUCT_MAX_DEGREE,
    STRUCT_GENUS,
    STRUCT_CLIQUEWIDTH,
    STRUCT_TREEDEPTH,
    STRUCT_MODULAR_WIDTH,
    STRUCT_TWIN_COVER_NUM,
    STRUCT_CUTWIDTH,
    STRUCT_BRANCHWIDTH,
    STRUCT_NUM_CUSTOM
} StructuralParam;

typedef struct {
    StructuralParam type;
    char*           name;
    int             value;
    bool            is_fpt_tractable;
    char*           typical_fpt_algo;
} StructuralParameter;

typedef struct {
    char*          problem_a;
    char*          problem_b;
    int            (*param_a_to_b)(int k, int n);
    int            (*param_b_to_a)(int k, int n);
    bool           a_is_fpt;
    bool           b_is_fpt;
    char*          note;
} ParamDuality;

typedef struct {
    int   index;
    char* param_name;
    char* example_easy_problem;
    char* example_hard_problem;
} ParamHierarchyEntry;

int param_estimate_vertex_cover_num(const ParamGraph* g);
int param_estimate_treewidth_lower(const ParamGraph* g);
int param_estimate_feedback_vertex_set(const ParamGraph* g);
void param_hierarchy_print(void);

typedef struct {
    char*           problem_name;
    ParamProblemID  pid;
    StructuralParam recommended_param;
    double          fpt_likelihood;
} FPTClassification;

FPTClassification* fpt_classify_problem(ParamProblemID pid, int n);
void               fpt_classification_print(const FPTClassification* fc);
void               fpt_classification_free(FPTClassification* fc);

#endif
