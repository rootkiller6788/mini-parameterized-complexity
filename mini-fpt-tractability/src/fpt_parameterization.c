/*
 * fpt_parameterization.c -- Parameterization Strategies (L2, L3)
 *
 * Implements structural parameter estimation, parameter hierarchy,
 * and FPT classification tools.
 *
 * Reference: Fellows, Jansen, Rosamond
 *   "Towards fully multivariate algorithmics" (2012)
 */
#include "fpt_tractability.h"
#include "fpt_parameterization.h"
#include <string.h>
#include <math.h>

/* Forward declaration */
static const char* struct_param_name(StructuralParam sp);

/* Structural Parameter Estimation */

int param_estimate_vertex_cover_num(const ParamGraph* g) {
    /* Lower bound: size of maximal matching.
     * Upper bound: 2 * (maximal matching size) by the 2-approximation.
     * Returns the matching size as a proxy. */
    if (!g) return -1;
    return pg_maximum_matching_size(g);
}

int param_estimate_treewidth_lower(const ParamGraph* g) {
    /* Lower bounds for treewidth:
     * - Minimum degree
     * - Size of largest complete minor
     * - Spectral bound
     * We use min degree as a simple lower bound (tw >= min_degree). */
    if (!g || g->n == 0) return 0;
    int min_d = g->n;
    for (int v = 0; v < g->n; v++)
        if (g->degrees[v] < min_d) min_d = g->degrees[v];
    if (g->n == 1) return 0;
    /* tw >= min_degree for graphs with at least 1 edge */
    return (g->m > 0) ? min_d : 0;
}

int param_estimate_feedback_vertex_set(const ParamGraph* g) {
    /* Estimate FVS number via m - n + c (cycle rank / cyclomatic number).
     * This is an upper bound: any FVS must hit all cycles.
     * For a connected graph: FVS >= m - n + 1 (each vertex removes
     * at most degree many edges from cycles). */
    if (!g) return -1;
    /* Count connected components via BFS on active vertices */
    bool* visited = calloc(g->n, sizeof(bool));
    int components = 0;
    for (int start = 0; start < g->n; start++) {
        if (visited[start]) continue;
        components++;
        /* Simple BFS */
        int* queue = malloc(g->n * sizeof(int));
        int qh = 0, qt = 0;
        queue[qt++] = start;
        visited[start] = true;
        while (qh < qt) {
            int v = queue[qh++];
            for (int j = 1; j <= g->adj_list[v][0]; j++) {
                int nb = g->adj_list[v][j];
                if (!visited[nb]) {
                    visited[nb] = true;
                    queue[qt++] = nb;
                }
            }
        }
        free(queue);
    }
    free(visited);
    /* Cyclomatic number: m - n + c */
    return g->m - g->n + components;
}

/* Parameter Hierarchy Printing */
void param_hierarchy_print(void) {
    printf("========== Structural Parameter Hierarchy ==========\n");
    printf("(Based on Fellows, Jansen, Rosamond 2012)\n\n");
    printf("Tier 1 (strongest FPT):\n");
    printf("  Vertex Cover Number <= Treewidth+1 <= Pathwidth\n");
    printf("  FPT for ALL problems parameterized by VC number\n\n");
    printf("Tier 2 (strong FPT):\n");
    printf("  Treewidth <= Pathwidth <= Treedepth\n");
    printf("  Courcelle: MSO-definable problems FPT for tw\n\n");
    printf("Tier 3 (moderate FPT):\n");
    printf("  Feedback Vertex Set Number\n");
    printf("  FPT for many problems via treewidth reduction\n\n");
    printf("Tier 4 (weaker):\n");
    printf("  Max Degree, Genus, Clique-width, Modular-width\n\n");
    printf("Key: VC <= FVS <= TW+PW <= CW <= unbounded\n");
    printf("Smaller parameter => more tractable problems.\n");
}

/* FPT Classification */
FPTClassification* fpt_classify_problem(ParamProblemID pid, int n) {
    FPTClassification* fc = calloc(1, sizeof(FPTClassification));
    if (!fc) return NULL;
    fc->pid = pid;
    fc->problem_name = strdup(fpt_problem_name(pid));
    FPTComplexityClass cls = fpt_class_of(pid);

    switch (cls) {
        case FPT_CLASS_FPT:
            fc->recommended_param = STRUCT_VERTEX_COVER_NUM;
            fc->fpt_likelihood = 1.0;
            break;
        case FPT_CLASS_W1:
            fc->recommended_param = STRUCT_TREEWIDTH;
            fc->fpt_likelihood = 0.3;
            break;
        case FPT_CLASS_W2:
            fc->recommended_param = STRUCT_VERTEX_COVER_NUM;
            fc->fpt_likelihood = 0.1;
            break;
        case FPT_CLASS_XP:
            fc->recommended_param = STRUCT_MAX_DEGREE;
            fc->fpt_likelihood = 0.05;
            break;
        case FPT_CLASS_PARANP:
            fc->recommended_param = STRUCT_NUM_CUSTOM;
            fc->fpt_likelihood = 0.0;
            break;
        default:
            fc->recommended_param = STRUCT_VERTEX_COVER_NUM;
            fc->fpt_likelihood = 0.5;
    }
    (void)n;
    return fc;
}

void fpt_classification_print(const FPTClassification* fc) {
    if (!fc) return;
    printf("FPT Classification: %s\n", fc->problem_name);
    printf("  Class: %s\n", fpt_class_name(fpt_class_of(fc->pid)));
    printf("  Recommended param: %s\n", struct_param_name(fc->recommended_param));
    printf("  FPT likelihood: %.2f\n", fc->fpt_likelihood);
}

void fpt_classification_free(FPTClassification* fc) {
    if (!fc) return;
    free(fc->problem_name);
    free(fc);
}

/* Structural Parameter Utilities */

static const char* struct_param_name(StructuralParam sp) {
    switch (sp) {
        case STRUCT_TREEWIDTH: return "Treewidth";
        case STRUCT_PATHWIDTH: return "Pathwidth";
        case STRUCT_VERTEX_COVER_NUM: return "Vertex Cover Number";
        case STRUCT_FEEDBACK_VERTEX_SET_NUM: return "FVS Number";
        case STRUCT_MAX_DEGREE: return "Max Degree";
        case STRUCT_GENUS: return "Genus";
        case STRUCT_CLIQUEWIDTH: return "Clique-width";
        case STRUCT_TREEDEPTH: return "Treedepth";
        case STRUCT_MODULAR_WIDTH: return "Modular-width";
        case STRUCT_TWIN_COVER_NUM: return "Twin-cover Number";
        case STRUCT_CUTWIDTH: return "Cutwidth";
        case STRUCT_BRANCHWIDTH: return "Branchwidth";
        default: return "Custom";
    }
}

/* Parameter Duality Analysis
 *
 * Some problems have "dual parameterizations":
 * e.g., VC: solution size k vs. above-guarantee parameter |V|/2 - k.
 * The Buss kernel works because the "above guarantee" parameter
 * is structurally bounded. */

void fpt_print_parameter_duality(void) {
    printf("========== Parameter Duality Examples ==========\n");
    printf("Problem          Standard k       Dual k'\n");
    printf("--------------------------------------------------\n");
    printf("Vertex Cover     |S|              |V(odd)| + above-guarantee\n");
    printf("Feedback VS      |S|              |E| - |V| + 1 (cycle rank)\n");
    printf("Clique           |S|              n - |S| (Independent Set)\n");
    printf("Dominating Set   |S|              n - |S| (Non-blocker)\n");
    printf("\nKey insight: dual parameterization can make a\n");
    printf("W[1]/W[2]-hard problem become FPT!\n");
}
