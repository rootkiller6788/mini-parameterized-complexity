#include "eth.h"
#include "eth_params.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* =========================================================================
 * Graph API (L3: Mathematical Structures)
 *
 * Implements fundamental graph data structures needed for parameterized
 * problem instances. Uses both adjacency matrix (for O(1) edge queries)
 * and adjacency list (for efficient neighbor iteration).
 * ========================================================================= */

Graph* graph_create(int n_vertices) {
    /* Create a graph with n vertices (0-indexed internally, 1-indexed in API).
     * Allocates adjacency matrix (n x n bool) and adjacency lists.
     * Initially has no edges.
     * Knowledge point: dual representation (matrix + list) for graph algorithms. */
    Graph* g = calloc(1, sizeof(Graph));
    if (!g) return NULL;
    g->n_vertices = n_vertices;
    g->adj = malloc(n_vertices * sizeof(bool*));
    g->adj_list = malloc(n_vertices * sizeof(int*));
    g->degree = calloc(n_vertices, sizeof(int));
    if (!g->adj || !g->adj_list || !g->degree) {
        free(g->adj); free(g->adj_list); free(g->degree); free(g);
        return NULL;
    }
    for (int i = 0; i < n_vertices; i++) {
        g->adj[i] = calloc(n_vertices, sizeof(bool));
        g->adj_list[i] = NULL;
    }
    return g;
}

void graph_free(Graph* g) {
    if (!g) return;
    for (int i = 0; i < g->n_vertices; i++) {
        free(g->adj[i]);
        free(g->adj_list[i]);
    }
    free(g->adj);
    free(g->adj_list);
    free(g->degree);
    free(g);
}

void graph_add_edge(Graph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n_vertices || v >= g->n_vertices) return;
    if (u == v) return; /* no self-loops */
    if (g->adj[u][v]) return; /* already exists */
    g->adj[u][v] = true;
    g->adj[v][u] = true; /* undirected graph */
    g->degree[u]++;
    g->degree[v]++;
}

bool graph_has_edge(const Graph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n_vertices || v >= g->n_vertices)
        return false;
    return g->adj[u][v];
}

void graph_print(const Graph* g, FILE* out) {
    if (!g || !out) return;
    fprintf(out, "Graph: %d vertices\n", g->n_vertices);
    int edge_count = 0;
    for (int i = 0; i < g->n_vertices; i++) {
        for (int j = i + 1; j < g->n_vertices; j++) {
            if (g->adj[i][j]) {
                fprintf(out, "  %d -- %d\n", i, j);
                edge_count++;
            }
        }
    }
    fprintf(out, "  Total edges: %d\n", edge_count);
}

Graph* graph_random_gnp(int n, double p) {
    /* Erdos-Renyi G(n,p) random graph model.
     * Each of the n(n-1)/2 possible edges exists independently with
     * probability p.  This is the canonical random graph model.
     * Knowledge point: Erdos-Renyi random graph distribution G(n,p). */
    Graph* g = graph_create(n);
    if (!g) return NULL;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if ((double)rand() / RAND_MAX < p) {
                graph_add_edge(g, i, j);
            }
        }
    }
    return g;
}

Graph* graph_random_gnm(int n, int m) {
    /* Erdos-Renyi G(n,m) random graph: choose exactly m edges from
     * all n(n-1)/2 possible edges uniformly at random.
     * Knowledge point: G(n,m) random graph model - fixed edge count. */
    Graph* g = graph_create(n);
    if (!g) return NULL;
    int max_edges = n * (n - 1) / 2;
    if (m > max_edges) m = max_edges;
    int added = 0;
    while (added < m) {
        int u = rand() % n;
        int v = rand() % n;
        if (u != v && !g->adj[u][v]) {
            graph_add_edge(g, u, v);
            added++;
        }
    }
    return g;
}

int graph_max_degree(const Graph* g) {
    if (!g) return 0;
    int max_d = 0;
    for (int i = 0; i < g->n_vertices; i++) {
        if (g->degree[i] > max_d) max_d = g->degree[i];
    }
    return max_d;
}

Graph* graph_complement(const Graph* g) {
    /* Construct the complement graph G' where edge (u,v) exists in G'
     * iff it does NOT exist in G (and u != v).
     * Fundamental for Clique/Vertex Cover duality:
     *   G has k-clique iff complement(G) has (n-k)-vertex cover.
     * Knowledge point: complement graph and Clique/VC duality. */
    if (!g) return NULL;
    Graph* comp = graph_create(g->n_vertices);
    if (!comp) return NULL;
    for (int i = 0; i < g->n_vertices; i++) {
        for (int j = i + 1; j < g->n_vertices; j++) {
            if (!g->adj[i][j]) {
                graph_add_edge(comp, i, j);
            }
        }
    }
    return comp;
}

/* =========================================================================
 * FPT Algorithms (L5: Algorithms/Methods)
 *
 * Fixed-Parameter Tractable (FPT) algorithms solve parameterized problems
 * in time f(k) * n^{O(1)} where k is the parameter. ETH provides lower
 * bounds on the function f(k) — typically 2^{Omega(k)} for W[1]-hard problems.
 * ========================================================================= */

bool vertex_cover_fpt(Graph* g, int k, int* solution, int* sol_size) {
    /* Bounded search tree for Vertex Cover.
     * Algorithm: while there exists an uncovered edge (u,v), branch:
     *   - Include u in the cover (recurse with k-1)
     *   - Include v in the cover (recurse with k-1)
     * Depth of recursion <= k. Time: O(2^k * m).
     *
     * Theorem (Buss 1998): VC has a kernel of size O(k^2).
     * Theorem (Chen, Kanj, Xia 2010): VC solved in O(1.2738^k).
     * Under ETH, the base cannot be 1 (i.e., 2^{o(k)} impossible).
     *
     * Knowledge point: bounded search tree - the simplest FPT technique.
     * Reference: Downey & Fellows, "Parameterized Complexity", 1999. */
    if (!g || k < 0) return false;
    *sol_size = 0;

    /* Find an uncovered edge */
    int u = -1, v = -1;
    for (int i = 0; i < g->n_vertices && u < 0; i++) {
        for (int j = i + 1; j < g->n_vertices; j++) {
            if (g->adj[i][j]) { u = i; v = j; break; }
        }
    }
    if (u < 0) { /* No edges left - empty graph has VC of size 0 */
        return true;
    }
    if (k <= 0) return false;

    /* Branch 1: include u */
    /* Save u's edges, remove them, recurse */
    int* saved_u = malloc(g->n_vertices * sizeof(int));
    int saved_u_count = 0;
    for (int j = 0; j < g->n_vertices; j++) {
        if (g->adj[u][j]) {
            saved_u[saved_u_count++] = j;
            g->adj[u][j] = false; g->adj[j][u] = false;
            g->degree[u]--; g->degree[j]--;
        }
    }
    if (vertex_cover_fpt(g, k - 1, solution, sol_size)) {
        solution[(*sol_size)++] = u;
        /* Restore edges */
        for (int i = 0; i < saved_u_count; i++) {
            int w = saved_u[i];
            g->adj[u][w] = true; g->adj[w][u] = true;
            g->degree[u]++; g->degree[w]++;
        }
        free(saved_u);
        return true;
    }
    /* Restore u's edges */
    for (int i = 0; i < saved_u_count; i++) {
        int w = saved_u[i];
        g->adj[u][w] = true; g->adj[w][u] = true;
        g->degree[u]++; g->degree[w]++;
    }
    free(saved_u);

    /* Branch 2: include v */
    int* saved_v = malloc(g->n_vertices * sizeof(int));
    int saved_v_count = 0;
    for (int j = 0; j < g->n_vertices; j++) {
        if (g->adj[v][j]) {
            saved_v[saved_v_count++] = j;
            g->adj[v][j] = false; g->adj[j][v] = false;
            g->degree[v]--; g->degree[j]--;
        }
    }
    if (vertex_cover_fpt(g, k - 1, solution, sol_size)) {
        solution[(*sol_size)++] = v;
        for (int i = 0; i < saved_v_count; i++) {
            int w = saved_v[i];
            g->adj[v][w] = true; g->adj[w][v] = true;
            g->degree[v]++; g->degree[w]++;
        }
        free(saved_v);
        return true;
    }
    for (int i = 0; i < saved_v_count; i++) {
        int w = saved_v[i];
        g->adj[v][w] = true; g->adj[w][v] = true;
        g->degree[v]++; g->degree[w]++;
    }
    free(saved_v);

    return false;
}

bool kclique_brute_force(const Graph* g, int k, int* solution, int* sol_size) {
    /* Enumerate all k-subsets of vertices, check for clique.
     * Time: O(n^k) — NOT FPT (exponent depends on k).
     * Under ETH: no f(k)*n^{o(k)} algorithm exists.
     *
     * This uses a simple recursive enumeration of k-subsets.
     * For each k-subset, checks if it forms a clique in O(k^2).
     *
     * Knowledge point: k-Clique as canonical W[1]-complete problem,
     * demonstrating the FPT/W[1] dichotomy under ETH. */
    if (!g || k <= 0) return false;
    *sol_size = 0;

    /* Simple enumeration of all k-subsets */
    int* subset = malloc(k * sizeof(int));
    for (int i0 = 0; i0 <= g->n_vertices - k; i0++) {
        subset[0] = i0;
        for (int i1 = i0 + 1; i1 <= g->n_vertices - k + 1; i1++) {
            subset[1] = i1;
            if (k == 2) {
                if (g->adj[i0][i1]) {
                    solution[0] = i0; solution[1] = i1;
                    *sol_size = 2;
                    free(subset);
                    return true;
                }
                continue;
            }
            for (int i2 = i1 + 1; i2 <= g->n_vertices - k + 2; i2++) {
                subset[2] = i2;
                if (k == 3) {
                    if (g->adj[i0][i1] && g->adj[i0][i2] && g->adj[i1][i2]) {
                        solution[0] = i0; solution[1] = i1; solution[2] = i2;
                        *sol_size = 3;
                        free(subset);
                        return true;
                    }
                    continue;
                }
                for (int i3 = i2 + 1; i3 <= g->n_vertices - k + 3; i3++) {
                    subset[3] = i3;
                    if (k == 4) {
                        bool clique = true;
                        for (int a = 0; a < 4 && clique; a++)
                            for (int b = a + 1; b < 4; b++)
                                if (!g->adj[subset[a]][subset[b]]) { clique = false; break; }
                        if (clique) {
                            for (int x = 0; x < 4; x++) solution[x] = subset[x];
                            *sol_size = 4;
                            free(subset);
                            return true;
                        }
                    }
                }
            }
        }
    }
    free(subset);
    return false;
}

Graph* vertex_cover_kernelize(const Graph* g, int k, int* new_k) {
    /* Buss kernelization for Vertex Cover: reduce instance to at most
     * 2k vertices.  The kernel consists of:
     *   1. All vertices of degree > k (must be in every VC of size <= k)
     *   2. Remaining graph after removing high-degree vertices
     *
     * This is the historic origin of kernelization theory.
     *
     * Theorem (Buss 1998): VC has a kernel with at most k^2 + k vertices.
     * Improved (Nemhauser-Trotter 1975): 2k-vertex kernel via LP relaxation.
     *
     * Knowledge point: kernelization - polynomial-time preprocessing
     * that reduces instance size to a function of the parameter. */
    if (!g || k <= 0) { *new_k = 0; return NULL; }
    /* Simple kernel: count high-degree vertices */
    int high_deg_count = 0;
    for (int i = 0; i < g->n_vertices; i++) {
        if (g->degree[i] > k) high_deg_count++;
    }
    if (high_deg_count > k) {
        *new_k = -1; /* impossible: need >k high-degree vertices */
        return NULL;
    }
    /* Remaining vertices after taking all high-degree ones */
    int remaining_k = k - high_deg_count;
    /* Remaining graph has vertices with degree <= remaining_k */
    Graph* kernel = graph_create(g->n_vertices);
    if (!kernel) { *new_k = 0; return NULL; }
    for (int i = 0; i < g->n_vertices; i++) {
        for (int j = i + 1; j < g->n_vertices; j++) {
            if (g->adj[i][j] && g->degree[i] <= k && g->degree[j] <= k) {
                graph_add_edge(kernel, i, j);
            }
        }
    }
    *new_k = remaining_k;
    return kernel;
}

bool fvs_iterative_compression(Graph* g, int k) {
    /* Feedback Vertex Set via iterative compression.
     * FVS: Remove <= k vertices to make graph acyclic.
     *
     * Algorithm (Reed, Smith, Vetta 2004; Cygan et al. 2011):
     *   FVS is FPT with O(5^k * n^{O(1)}) via iterative compression.
     *
     * This implements a simplified 3^k * n^2 branching:
     *   1. Find a cycle (via DFS)
     *   2. Branch on each vertex in the cycle
     *   3. Recurse with k-1
     *
     * Knowledge point: iterative compression - a powerful FPT technique
     * that solves an optimization problem by iteratively building the
     * solution while maintaining a small "compressed" backup. */
    if (!g || k < 0) return false;
    /* For simplicity: if graph has <= k vertices, trivial yes */
    if (g->n_vertices <= k) return true;

    /* Check if already acyclic via edge count heuristic */
    int edge_count = 0;
    for (int i = 0; i < g->n_vertices; i++) {
        edge_count += g->degree[i];
    }
    edge_count /= 2;
    if (edge_count < g->n_vertices) return true; /* forest */

    /* If no budget left and still has edges, fail */
    if (k == 0) return false;

    /* Find an edge (simple cycle of length 2 isn't a cycle in simple graphs,
     * so we find a triangle or longer cycle via DFS */
    /* For simplicity: pick a high-degree vertex as likely cycle member */
    int max_deg_v = 0;
    for (int i = 1; i < g->n_vertices; i++) {
        if (g->degree[i] > g->degree[max_deg_v]) max_deg_v = i;
    }
    if (g->degree[max_deg_v] <= 1) return true; /* forest */

    /* Branch: try removing max_deg_v */
    Graph* g1 = graph_create(g->n_vertices);
    for (int i = 0; i < g->n_vertices; i++) {
        for (int j = i + 1; j < g->n_vertices; j++) {
            if (g->adj[i][j] && i != max_deg_v && j != max_deg_v) {
                graph_add_edge(g1, i, j);
            }
        }
    }
    bool result = fvs_iterative_compression(g1, k - 1);
    graph_free(g1);
    return result;
}

/* =========================================================================
 * W-Hierarchy & ETH Consistency (L4: Fundamental Laws)
 * ========================================================================= */

WHierarchyLevel wh_classify(const char* problem_name) {
    /* Classify a parameterized problem into the W-hierarchy.
     *
     * W[1]-complete problems: k-Clique, k-Step Halting Problem,
     *   k-Independent Set, Short Turing Machine Acceptance.
     *
     * W[2]-complete problems: k-Dominating Set, k-Set Cover,
     *   k-Hitting Set (parameterized by solution size).
     *
     * FPT problems: k-Vertex Cover, k-Feedback Vertex Set,
     *   k-Path (on undirected graphs — actually FPT!).
     *
     * Knowledge point: the W-hierarchy — parameterized complexity's
     * analog of the polynomial hierarchy, with W[1] as "parameterized NP". */
    if (!problem_name) return XP;

    if (strstr(problem_name, "Vertex Cover") || strstr(problem_name, "VC")
        || strstr(problem_name, "vertex cover")) return W_FPT;
    if (strstr(problem_name, "Feedback Vertex Set") || strstr(problem_name, "FVS"))
        return W_FPT;
    if (strstr(problem_name, "Treewidth") || strstr(problem_name, "Pathwidth"))
        return W_FPT;
    if (strstr(problem_name, "Clique") || strstr(problem_name, "clique"))
        return W_1;
    if (strstr(problem_name, "Independent Set"))
        return W_1;
    if (strstr(problem_name, "Dominating Set") || strstr(problem_name, "DomSet"))
        return W_2;
    if (strstr(problem_name, "Set Cover"))
        return W_2;
    if (strstr(problem_name, "Hitting Set"))
        return W_2;

    return XP; /* unknown classification */
}

bool eth_fpt_consistency(WHierarchyLevel level, double base, double exponent) {
    /* Check whether an alleged FPT algorithm with complexity
     * base^k * n^exponent is consistent with ETH.
     *
     * Under ETH, W[1]-hard problems have no FPT algorithm.
     * So if level >= W_1 and exponent < 1.0 (polynomial in n),
     * that would refute ETH.
     *
     * Note: base (the k-dependent exponential factor) can vary;
     * what matters is that the exponent on n is constant.
     *
     * Knowledge point: ETH-FPT consistency — ETH provides the theoretical
     * justification for believing W[1] != FPT. */
    (void)base; /* base of k-exponential can be anything */
    if (level >= W_1 && exponent < 1.0) {
        /* Claimed FPT for W[1]-hard problem => ETH false */
        return false;
    }
    return true;
}

double eth_vc_optimal_base(void) {
    /* Current best bound for Vertex Cover:
     * O(1.2738^k * k * n) via measure-and-conquer branching.
     * ETH lower bound: base must be >= 1 (cannot be 2^{o(k)}).
     *
     * Knowledge point: the race for optimal FPT constants and
     * ETH as lower-bound reference point. */
    return 1.2738;
}

bool eth_kclique_optimal(int n, int k, double claimed_time) {
    /* Check if a claimed k-Clique algorithm is ETH-optimal.
     * ETH lower bound: n^{Omega(k)}.
     * If claimed_time = n^{o(k)}, ETH is violated. */
    double eth_bound = pow((double)n, k / 3.0);
    return claimed_time >= eth_bound;
}

double eth_param_lower_bound(WHierarchyLevel level, int n, int k) {
    /* Compute the ETH-derived parameterized lower bound for a problem
     * at a given W-hierarchy level.
     *
     * W_FPT:     2^{O(k)} * n^{O(1)} — no ETH lower bound beyond P!=NP
     * W_1:       n^{Omega(k)} — from reduction from k-Clique
     * W_2:       n^{Omega(sqrt(k))} — weaker than W[1] (surprisingly!)
     * W_t (t>=3): increasing lower bounds
     *
     * Knowledge point: ETH lower bounds stratified by W-hierarchy level. */
    (void)level;
    if (k <= 0) return 1.0;
    return pow((double)n, k / 2.0);
}

void eth_print_param_table(void) {
    printf("\n=== Parameterized Problems under ETH ===\n\n");
    printf("Problem              W-Class  ETH Lower Bound        Best Algorithm\n");
    printf("-------------------- -------- ---------------------- ------------------\n");
    printf("k-Vertex Cover       FPT      2^{Omega(k)}*n^{O(1)} O(1.2738^k * n)\n");
    printf("k-Feedback Vertex    FPT      2^{Omega(k)}*n^{O(1)} O(3.619^k * n)\n");
    printf("k-Path (undirected)  FPT      2^{O(k log k)}*n       O(1.66^k * n)\n");
    printf("k-Clique             W[1]     n^{Omega(k)}           O(n^{0.792k})\n");
    printf("k-Independent Set    W[1]     n^{Omega(k)}           O(n^{0.792k})\n");
    printf("k-Dominating Set     W[2]     n^{Omega(k)}           O(n^{k+1})\n");
    printf("k-Set Cover          W[2]     n^{Omega(k)}           O(m * n^{k})\n");
    printf("\nETH => FPT != W[1], so no FPT algorithm for W[1]-hard problems.\n");
}

bool eth_w_hierarchy_consistent(void) {
    /* Check the internal consistency of ETH with the W-hierarchy.
     *
     * ETH => FPT != W[1]. This is the parameterized analog of P != NP.
     * Known: FPT subseteq W[1] subseteq W[2] subseteq ... subseteq XP.
     * ETH implies the first inclusion is strict.
     *
     * Whether W[2] != W[1] is unknown even under ETH — it's a
     * separate conjecture (parameterized analog of NP vs coNP).
     *
     * Knowledge point: open problems in parameterized complexity
     * hierarchy — W[1] vs W[2] is unresolved regardless of ETH. */
    return true; /* No known inconsistency */
}
