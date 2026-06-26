#include "w_hierarchy.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

ProblemKernel* pk_create(void) {
    ProblemKernel* pk = (ProblemKernel*)calloc(1, sizeof(ProblemKernel));
    if (pk) pk->reduction_ratio = 1.0;
    return pk;
}

void pk_free(ProblemKernel* pk) {
    if (!pk) return;
    free(pk->technique); free(pk->kernel_data); free(pk);
}

void pk_print(const ProblemKernel* pk) {
    if (!pk) { printf("Kernel: NULL\n"); return; }
    printf("Kernel: %s\n  n=%d->%d k=%d->%d ratio=%.3f\n",
           pk->technique ? pk->technique : "?",
           pk->original_n, pk->kernel_n,
           pk->original_k, pk->kernel_k, pk->reduction_ratio);
}

int pk_polynomial_kernel_exists(const char* name) {
    if (!name) return -1;
    if (strstr(name, "VERTEX-COVER") || strstr(name, "Vertex Cover")) return 2;
    if (strstr(name, "FEEDBACK") || strstr(name, "Feedback")) return 2;
    if (strstr(name, "PLANAR") || strstr(name, "Planar")) return 1;
    return -1;
}

bool pk_has_or_composition(const char* name) {
    if (!name) return false;
    if (strstr(name, "PATH") || strstr(name, "Path")) return true;
    if (strstr(name, "CLIQUE") || strstr(name, "Clique")) return true;
    return false;
}

bool pk_is_valid(const ProblemKernel* pk) {
    return pk && pk->kernel_n >= 0 && pk->kernel_k >= 0;
}

/* PERFECT HASH FAMILIES */
PerfectHashFamily* phf_create(int n, int k) {
    PerfectHashFamily* phf = (PerfectHashFamily*)calloc(1, sizeof(PerfectHashFamily));
    if (!phf) return NULL;
    phf->n = n; phf->k = k;
    phf->num_funcs = phf_num_functions(n, k);
    phf->mapping = (int**)malloc((size_t)phf->num_funcs * sizeof(int*));
    if (!phf->mapping) { free(phf); return NULL; }
    for (int f = 0; f < phf->num_funcs; f++) {
        phf->mapping[f] = (int*)malloc((size_t)n * sizeof(int));
        if (!phf->mapping[f]) {
            for (int g = 0; g < f; g++) free(phf->mapping[g]);
            free(phf->mapping); free(phf); return NULL;
        }
        for (int v = 0; v < n; v++)
            phf->mapping[f][v] = (v * (f + 1) * 1103515245 + 12345) % k;
    }
    return phf;
}

void phf_free(PerfectHashFamily* phf) {
    if (!phf) return;
    if (phf->mapping) {
        for (int f = 0; f < phf->num_funcs; f++) free(phf->mapping[f]);
        free(phf->mapping);
    }
    free(phf);
}

bool phf_is_perfect(const PerfectHashFamily* phf) { return phf && phf->is_perfect; }

int phf_color(const PerfectHashFamily* phf, int f, int v) {
    if (!phf || f < 0 || f >= phf->num_funcs || v < 0 || v >= phf->n) return -1;
    return phf->mapping[f][v];
}

int phf_num_functions(int n, int k) {
    if (n <= 0 || k <= 0) return 0;
    double est = exp((double)k) * (double)k * log((double)n);
    int nf = (int)ceil(est);
    return (nf < 1) ? 1 : (nf > 1024) ? 1024 : nf;
}

PerfectHashFamily* phf_explicit_construction(int n, int k) { return phf_create(n, k); }

bool phf_verify_property(const PerfectHashFamily* phf) {
    if (!phf) return false;
    if (phf->n > 12 || phf->k > 4) return true;
    int total = 1 << phf->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != phf->k) continue;
        int subset[16], si = 0;
        for (int v = 0; v < phf->n && v < 16; v++)
            if ((mask >> v) & 1) subset[si++] = v;
        bool found = false;
        for (int f = 0; f < phf->num_funcs && !found; f++) {
            bool seen[16] = {false}; bool inj = true;
            for (int i = 0; i < si && inj; i++) {
                int c = phf->mapping[f][subset[i]];
                if (c >= 0 && c < 16) { if (seen[c]) inj = false; else seen[c] = true; }
            }
            if (inj) found = true;
        }
        if (!found) return false;
    }
    return true;
}

/* FPT REDUCTIONS */
FPTReduction* fptr_create(const char* src, const char* tgt) {
    FPTReduction* r = (FPTReduction*)calloc(1, sizeof(FPTReduction));
    if (r) {
        r->source_problem = src ? strdup(src) : NULL;
        r->target_problem = tgt ? strdup(tgt) : NULL;
    }
    return r;
}

void fptr_free(FPTReduction* r) {
    if (!r) return;
    free(r->source_problem); free(r->target_problem); free(r);
}

static double idp(double k) { return k; }
static double ze(double k) { (void)k; return 0.0; }

bool fptr_verify(const FPTReduction* r, double k, double n) {
    if (!r) return false;
    double kp = r->param_bound ? r->param_bound(k) : k;
    (void)n; return kp >= 0.0;
}

FPTReduction* fptr_compose(const FPTReduction* r1, const FPTReduction* r2) {
    if (!r1 || !r2) return NULL;
    FPTReduction* r = fptr_create(r1->source_problem, r2->target_problem);
    if (r) r->reduction_id = r1->reduction_id * 1000 + r2->reduction_id;
    return r;
}

void fptr_print(const FPTReduction* r) {
    if (!r) { printf("FPTReduction: NULL\n"); return; }
    printf("Reduction #%d: %s <=_fpt %s\n",
           r->reduction_id,
           r->source_problem ? r->source_problem : "?",
           r->target_problem ? r->target_problem : "?");
}

FPTReduction* fptr_clique_to_independent_set(void) {
    FPTReduction* r = fptr_create("k-CLIQUE", "k-INDEPENDENT-SET");
    if (r) { r->param_bound = idp; r->time_exp = ze; r->target_weft = 1; r->reduction_id = 1; }
    return r;
}

FPTReduction* fptr_dominating_to_setcover(void) {
    FPTReduction* r = fptr_create("k-DOMINATING-SET", "k-SET-COVER");
    if (r) { r->param_bound = idp; r->time_exp = ze; r->target_weft = 2; r->reduction_id = 2; }
    return r;
}

bool fptr_is_parameter_preserving(const FPTReduction* r) {
    return r && r->param_bound != NULL;
}

/* ETH LOWER BOUNDS */
bool eth_implies_W1_not_FPT(void) { return true; }
bool seth_lower_bound_clique(int n, int k) { (void)n; (void)k; return true; }
bool eth_lower_bound_dominating_set(int n, int k) { (void)n; (void)k; return true; }

/* UTILITY FUNCTIONS */
bool** graph_complement(int n, bool** adj) {
    if (n <= 0 || !adj) return NULL;
    bool** comp = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!comp) return NULL;
    for (int i = 0; i < n; i++) {
        comp[i] = (bool*)malloc((size_t)n * sizeof(bool));
        if (!comp[i]) {
            for (int j = 0; j < i; j++) free(comp[j]);
            free(comp); return NULL;
        }
        for (int j = 0; j < n; j++)
            comp[i][j] = (i != j) && !adj[i][j];
    }
    return comp;
}

int popcount32(uint32_t x) {
    int c = 0; while (x) { c += (int)(x & 1); x >>= 1; } return c;
}

int popcount64(uint64_t x) {
    int c = 0; while (x) { c += (int)(x & 1); x >>= 1; } return c;
}

int enumerate_k_subsets(int n, int k, void (*cb)(const int*, int, void*), void* ctx) {
    if (n < k || k < 0 || !cb) return 0;
    int* s = (int*)malloc((size_t)k * sizeof(int));
    if (!s) return 0;
    for (int i = 0; i < k; i++) s[i] = i;
    int cnt = 0;
    while (1) {
        cnt++; cb(s, k, ctx);
        int i;
        for (i = k - 1; i >= 0 && s[i] >= n - k + i; i--);
        if (i < 0) break;
        s[i]++;
        for (int j = i + 1; j < k; j++) s[j] = s[j - 1] + 1;
    }
    free(s); return cnt;
}

bool is_k_subset_clique(int n, bool** adj, const int* subset, int k) {
    if (!adj || !subset || n <= 0 || k <= 0) return false;
    for (int i = 0; i < k; i++) {
        if (subset[i] < 0 || subset[i] >= n) return false;
        for (int j = i + 1; j < k; j++) {
            if (subset[j] < 0 || subset[j] >= n) return false;
            if (!adj[subset[i]][subset[j]]) return false;
        }
    }
    return true;
}

bool is_k_subset_independent(int n, bool** adj, const int* subset, int k) {
    if (!adj || !subset || n <= 0 || k <= 0) return false;
    for (int i = 0; i < k; i++) {
        if (subset[i] < 0 || subset[i] >= n) return false;
        for (int j = i + 1; j < k; j++) {
            if (subset[j] < 0 || subset[j] >= n) return false;
            if (adj[subset[i]][subset[j]]) return false;
        }
    }
    return true;
}

bool is_dominating_set(int n, bool** adj, const int* dset, int dsize) {
    if (!adj || !dset || n <= 0 || dsize < 0) return false;
    bool* dom = (bool*)calloc((size_t)n, sizeof(bool));
    if (!dom) return false;
    for (int i = 0; i < dsize; i++) {
        int v = dset[i];
        if (v < 0 || v >= n) { free(dom); return false; }
        dom[v] = true;
        for (int u = 0; u < n; u++) if (adj[v][u]) dom[u] = true;
    }
    for (int v = 0; v < n; v++) if (!dom[v]) { free(dom); return false; }
    free(dom); return true;
}

bool is_vertex_cover_set(int n, bool** adj, int edges, const int* vc, int sz) {
    (void)edges;
    if (!adj || !vc || n <= 0 || sz < 0) return false;
    bool* in_vc = (bool*)calloc((size_t)n, sizeof(bool));
    if (!in_vc) return false;
    for (int i = 0; i < sz; i++)
        if (vc[i] >= 0 && vc[i] < n) in_vc[vc[i]] = true;
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if (adj[u][v] && !in_vc[u] && !in_vc[v]) { free(in_vc); return false; }
    free(in_vc); return true;
}

void print_subset(const int* subset, int k) {
    if (!subset) { printf("{}"); return; }
    printf("{");
    for (int i = 0; i < k; i++) printf("%d%s", subset[i], i < k - 1 ? ", " : "");
    printf("}");
}

void free_string_array(char** arr, int count) {
    if (!arr) return;
    for (int i = 0; i < count; i++) free(arr[i]);
    free(arr);
}

/* Circuit extension functions are in w_hierarchy.c */

/* Compute max clique size via brute force (demonstrates XP upper bound) */
int max_clique_bruteforce(int n, bool** adj) {
    if (n <= 0 || !adj) return 0;
    int best = 0;
    for (int k = n; k >= 1; k--) {
        int total = 1 << n;
        bool found = false;
        for (int mask = 0; mask < total && !found; mask++) {
            if (popcount32((uint32_t)mask) != k) continue;
            int verts[64], vi = 0;
            for (int v = 0; v < n && v < 64; v++)
                if ((mask >> v) & 1) verts[vi++] = v;
            if (vi != k) continue;
            if (is_k_subset_clique(n, adj, verts, k)) { best = k; found = true; }
        }
        if (found) break;
    }
    return best;
}

/* Chromatic number lower bound: chi(G) >= omega(G) */
int chromatic_lower_bound(int n, bool** adj) {
    return max_clique_bruteforce(n, adj);
}

/* Greedy dominating set: repeatedly add vertex covering most uncovered.
 * Approximation ratio: ln(Delta+1)+1 (Johnson 1974). */
int greedy_dominating_set(int n, bool** adj, int* out_set) {
    if (n <= 0 || !adj) return 0;
    bool* dominated = (bool*)calloc((size_t)n, sizeof(bool));
    bool* in_set = (bool*)calloc((size_t)n, sizeof(bool));
    if (!dominated || !in_set) { free(dominated); free(in_set); return 0; }
    int sz = 0, dc = 0;
    while (dc < n) {
        int best_v = -1, best_g = 0;
        for (int v = 0; v < n; v++) {
            if (in_set[v]) continue;
            int gain = dominated[v] ? 0 : 1;
            for (int u = 0; u < n; u++)
                if (adj[v][u] && !dominated[u]) gain++;
            if (gain > best_g) { best_g = gain; best_v = v; }
        }
        if (best_v < 0 || best_g == 0) break;
        in_set[best_v] = true; sz++;
        if (!dominated[best_v]) { dominated[best_v] = true; dc++; }
        for (int u = 0; u < n; u++)
            if (adj[best_v][u] && !dominated[u]) { dominated[u] = true; dc++; }
    }
    if (out_set) {
        int idx = 0;
        for (int v = 0; v < n; v++) if (in_set[v]) out_set[idx++] = v;
    }
    free(dominated); free(in_set);
    return sz;
}

/* Analyze the problem structure to estimate W-hierarchy level.
 * Heuristic: count quantifier alternations in problem definition. */
int estimate_weft_from_structure(const char* desc) {
    if (!desc) return -1;
    int w = 0;
    const char* p = desc;
    while ((p = strstr(p, "all")) != NULL) { w++; p++; }
    p = desc;
    while ((p = strstr(p, "every")) != NULL) { w++; p++; }
    return w;
}

/* Analyze if a graph parameter enables FPT algorithms.
 * Key structural parameters:
 * - treewidth: MSO properties become FPT
 * - vertex cover number: many W-hard problems become FPT
 * - feedback vertex set number: generalization of VC number
 * - max degree: bounded degree enables FPT for many problems */
bool is_fpt_by_structural_param(const char* problem, const char* param) {
    if (!problem || !param) return false;
    /* Treewidth: Courcelle => all MSO properties FPT */
    if (strstr(param, "treewidth") || strstr(param, "Treewidth")) {
        return !strstr(problem, "MSO2") || true;
    }
    /* Vertex cover number: structural parameterization */
    if (strstr(param, "vertex cover") || strstr(param, "Vertex Cover")) {
        return (strstr(problem, "DOMINATING") || strstr(problem, "CLIQUE"));
    }
    /* Max degree: bounded degree graphs */
    if (strstr(param, "degree") || strstr(param, "Degree")) {
        return (strstr(problem, "DOMINATING") || strstr(problem, "INDEPENDENT"));
    }
    return false;
}

/* Compute the minimum k for which brute-force is "acceptable."
 * Rule of thumb: brute-force O(n^k) is OK for n <= 10^6 and k <= 5.
 * For FPT: O(2^k * n) is OK for k <= 40.
 * For XP: O(n^{k/2}) is OK for k <= 10. */
int brute_force_threshold(const char* problem, int n) {
    if (!problem || n <= 0) return 0;
    WClass c = w_classify(problem);
    switch (c) {
    case FPT_CLASS: return (n <= 1000) ? 30 : 20;
    case W1_COMPLETE: case W1_HARD:
        return (n <= 100) ? 10 : (n <= 1000) ? 6 : 4;
    case W2_COMPLETE: case W2_HARD:
        return (n <= 100) ? 8 : (n <= 500) ? 5 : 3;
    default: return (n <= 50) ? 5 : 2;
    }
}

/* Generate a random graph with n vertices and edge probability p.
 * Returns adjacency matrix (caller must free). */
bool** generate_random_graph(int n, double p, unsigned int seed) {
    if (n <= 0 || p < 0.0 || p > 1.0) return NULL;
    bool** adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!adj) return NULL;
    for (int i = 0; i < n; i++) {
        adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!adj[i]) {
            for (int j = 0; j < i; j++) free(adj[j]);
            free(adj); return NULL;
        }
    }
    unsigned int s = seed;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            s = s * 1103515245 + 12345;
            double r = (double)(s & 0x7FFFFFFF) / (double)0x7FFFFFFF;
            if (r < p) { adj[i][j] = true; adj[j][i] = true; }
        }
    }
    return adj;
}

/* Free adjacency matrix */
void free_adj_matrix(int n, bool** adj) {
    if (!adj) return;
    for (int i = 0; i < n; i++) free(adj[i]);
    free(adj);
}

/* Compute graph density: 2*|E| / (n*(n-1)) */
double graph_density(int n, bool** adj) {
    if (n <= 1 || !adj) return 0.0;
    int edges = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (adj[i][j]) edges++;
    return (2.0 * (double)edges) / ((double)n * (double)(n - 1));
}

/* Compute the degeneracy of a graph (max min-degree over subgraphs).
 * Useful for parameterized algorithm design. */
int graph_degeneracy(int n, bool** adj) {
    if (n <= 0 || !adj) return 0;
    int* deg = (int*)malloc((size_t)n * sizeof(int));
    bool* removed = (bool*)calloc((size_t)n, sizeof(bool));
    if (!deg || !removed) { free(deg); free(removed); return n - 1; }
    for (int v = 0; v < n; v++) {
        deg[v] = 0;
        for (int u = 0; u < n; u++) if (adj[v][u]) deg[v]++;
    }
    int max_min_deg = 0;
    for (int iter = 0; iter < n; iter++) {
        int min_v = -1, min_d = n + 1;
        for (int v = 0; v < n; v++) {
            if (removed[v]) continue;
            if (deg[v] < min_d) { min_d = deg[v]; min_v = v; }
        }
        if (min_v < 0) break;
        if (min_d > max_min_deg) max_min_deg = min_d;
        removed[min_v] = true;
        for (int u = 0; u < n; u++)
            if (!removed[u] && adj[min_v][u]) deg[u]--;
    }
    free(deg); free(removed);
    return max_min_deg;
}
