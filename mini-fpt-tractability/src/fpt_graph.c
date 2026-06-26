/*
 * fpt_graph.c — Graph Operations for Parameterized Algorithms
 *
 * Implements graph representation, construction, and queries
 * optimized for parameterized algorithm access patterns:
 *   - O(1) adjacency queries via matrix
 *   - O(deg(v)) neighbor iteration via adjacency lists
 *   - Degree-aware vertex selection for branching heuristics
 *
 * Theorem (Downey-Fellows §3.2.1):
 *   VC on graphs of maximum degree d can be solved in O(d^k * n) time.
 *
 * Reference: Cygan et al. §3, Downey & Fellows §3
 */

#include "fpt_tractability.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ── Graph Construction ─────────────────────────────────────── */
ParamGraph* pg_create(int n) {
    ParamGraph* g = malloc(sizeof(ParamGraph));
    if (!g) return NULL;
    g->n = n;
    g->m = 0;
    g->max_degree = 0;
    g->min_degree = n > 0 ? n : 0;
    g->is_bipartite = true;
    g->degrees = calloc(n, sizeof(int));

    g->adj = malloc(n * sizeof(int*));
    g->adj_list = malloc(n * sizeof(int*));
    g->coloring = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        g->adj[i] = calloc(n, sizeof(int));
        g->adj_list[i] = calloc(n + 1, sizeof(int)); /* [0] = degree */
        g->coloring[i] = -1;
    }
    return g;
}

void pg_free(ParamGraph* g) {
    if (!g) return;
    for (int i = 0; i < g->n; i++) {
        free(g->adj[i]);
        free(g->adj_list[i]);
    }
    free(g->adj);
    free(g->adj_list);
    free(g->degrees);
    free(g->coloring);
    free(g);
}

void pg_add_edge(ParamGraph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n || v >= g->n || u == v) return;
    if (g->adj[u][v]) return; /* Already present, avoid double count */

    g->adj[u][v] = g->adj[v][u] = 1;
    g->m++;

    /* Update adjacency list */
    int du = ++g->adj_list[u][0];
    g->adj_list[u][du] = v;
    int dv = ++g->adj_list[v][0];
    g->adj_list[v][dv] = u;

    g->degrees[u] = du;
    g->degrees[v] = dv;

    if (du > g->max_degree) g->max_degree = du;
    if (dv > g->max_degree) g->max_degree = dv;
}

bool pg_has_edge(const ParamGraph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n || v >= g->n) return false;
    return g->adj[u][v] == 1;
}

int pg_degree(const ParamGraph* g, int v) {
    if (!g || v < 0 || v >= g->n) return -1;
    return g->degrees[v];
}

int pg_max_degree(const ParamGraph* g) {
    return g ? g->max_degree : -1;
}

void pg_compute_degrees(ParamGraph* g) {
    if (!g) return;
    g->max_degree = 0;
    g->min_degree = g->n;
    for (int v = 0; v < g->n; v++) {
        int d = g->adj_list[v][0];
        g->degrees[v] = d;
        if (d > g->max_degree) g->max_degree = d;
        if (d < g->min_degree) g->min_degree = d;
    }
    if (g->n == 0) g->min_degree = 0;
}

/* ── Graph Generators ───────────────────────────────────────── */
ParamGraph* pg_create_complete(int n) {
    ParamGraph* g = pg_create(n);
    if (!g) return NULL;
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            pg_add_edge(g, u, v);
    return g;
}

ParamGraph* pg_create_cycle(int n) {
    ParamGraph* g = pg_create(n);
    if (!g) return NULL;
    for (int i = 0; i < n; i++)
        pg_add_edge(g, i, (i + 1) % n);
    return g;
}

ParamGraph* pg_create_grid(int rows, int cols) {
    int n = rows * cols;
    ParamGraph* g = pg_create(n);
    if (!g) return NULL;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int idx = r * cols + c;
            if (r + 1 < rows) pg_add_edge(g, idx, (r+1)*cols + c);
            if (c + 1 < cols) pg_add_edge(g, idx, r*cols + c + 1);
        }
    }
    return g;
}

ParamGraph* pg_create_random(int n, double edge_prob) {
    ParamGraph* g = pg_create(n);
    if (!g) return NULL;
    srand(42);
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if ((double)rand() / RAND_MAX < edge_prob)
                pg_add_edge(g, u, v);
    return g;
}

ParamGraph* pg_create_bipartite(int left, int right, double edge_prob) {
    int n = left + right;
    ParamGraph* g = pg_create(n);
    if (!g) return NULL;
    g->is_bipartite = true;
    for (int i = 0; i < left; i++) g->coloring[i] = 0;
    for (int i = 0; i < right; i++) g->coloring[left + i] = 1;
    srand(123);
    for (int u = 0; u < left; u++)
        for (int v = 0; v < right; v++)
            if ((double)rand() / RAND_MAX < edge_prob)
                pg_add_edge(g, u, left + v);
    return g;
}

void pg_print(const ParamGraph* g) {
    if (!g) { printf("NULL graph\n"); return; }
    printf("ParamGraph{n=%d, m=%d, max_deg=%d, min_deg=%d}\n",
           g->n, g->m, g->max_degree, g->min_degree);
    for (int v = 0; v < g->n && v < 10; v++) {
        printf("  v%d (deg=%d): ", v, g->degrees[v]);
        for (int j = 1; j <= g->adj_list[v][0] && j <= 5; j++)
            printf("%d ", g->adj_list[v][j]);
        if (g->adj_list[v][0] > 5) printf("...");
        printf("\n");
    }
    if (g->n > 10) printf("  ... (%d more vertices)\n", g->n - 10);
}

/* ── Additional Graph Operations ──────────────────────────────── */

/* Graph complement */
ParamGraph* pg_create_complement(const ParamGraph* g) {
    if (!g) return NULL;
    int n = g->n;
    ParamGraph* c = pg_create(n);
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if (!g->adj[u][v])
                pg_add_edge(c, u, v);
    pg_compute_degrees(c);
    return c;
}

/* Graph power G^k: edges between vertices at distance <= k */
ParamGraph* pg_create_power(const ParamGraph* g, int k) {
    if (!g || k < 1) return NULL;
    int n = g->n;
    ParamGraph* p = pg_create(n);
    /* Floyd-Warshall for all-pairs shortest paths */
    int** dist = malloc(n * sizeof(int*));
    for (int i = 0; i < n; i++) {
        dist[i] = malloc(n * sizeof(int));
        for (int j = 0; j < n; j++)
            dist[i][j] = (i == j) ? 0 : (g->adj[i][j] ? 1 : n + 1);
    }
    for (int mid = 0; mid < n; mid++)
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (dist[i][mid] + dist[mid][j] < dist[i][j])
                    dist[i][j] = dist[i][mid] + dist[mid][j];
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if (dist[u][v] <= k)
                pg_add_edge(p, u, v);
    for (int i = 0; i < n; i++) free(dist[i]);
    free(dist);
    pg_compute_degrees(p);
    return p;
}

/* Check if graph is chordal (every cycle of length >= 4 has a chord) */
static int pg_perfect_elimination_ordering(const ParamGraph* g, int* order) {
    int n = g->n;
    bool* processed = calloc(n, sizeof(bool));
    int* deg = malloc(n * sizeof(int));
    for (int v = 0; v < n; v++) deg[v] = g->degrees[v];

    for (int i = 0; i < n; i++) {
        /* Find unprocessed vertex with max degree among unprocessed */
        int best = -1, best_deg = -1;
        for (int v = 0; v < n; v++) {
            if (processed[v]) continue;
            /* Count unprocessed neighbors */
            int d = 0;
            for (int j = 1; j <= g->adj_list[v][0]; j++)
                if (!processed[g->adj_list[v][j]]) d++;
            if (d > best_deg) { best_deg = d; best = v; }
        }
        if (best < 0) break;
        order[n - 1 - i] = best;
        processed[best] = true;
    }
    free(processed); free(deg);
    return n;
}

bool pg_is_chordal(const ParamGraph* g) {
    if (!g || g->n <= 2) return true;
    int* order = malloc(g->n * sizeof(int));
    pg_perfect_elimination_ordering(g, order);
    /* Verify elimination ordering: for each v, its later (in order)
     * neighbors form a clique */
    int* pos = malloc(g->n * sizeof(int));
    for (int i = 0; i < g->n; i++) pos[order[i]] = i;

    bool chordal = true;
    for (int vi = 0; vi < g->n && chordal; vi++) {
        int v = order[vi];
        /* Find later neighbors of v */
        int later_count = 0;
        int* later = malloc(g->degrees[v] * sizeof(int));
        for (int j = 1; j <= g->adj_list[v][0]; j++) {
            int nb = g->adj_list[v][j];
            if (pos[nb] > vi)
                later[later_count++] = nb;
        }
        /* Check they form a clique */
        for (int a = 0; a < later_count && chordal; a++)
            for (int b = a + 1; b < later_count && chordal; b++)
                if (!g->adj[later[a]][later[b]])
                    chordal = false;
        free(later);
    }
    free(order); free(pos);
    return chordal;
}

/* Compute degeneracy (max min-degree over all subgraphs) */
int pg_degeneracy(const ParamGraph* g) {
    if (!g) return -1;
    int n = g->n;
    bool* removed = calloc(n, sizeof(bool));
    int* deg = malloc(n * sizeof(int));
    for (int v = 0; v < n; v++) deg[v] = g->degrees[v];
    int degeneracy = 0;
    for (int step = 0; step < n; step++) {
        int min_v = -1, min_d = n + 1;
        for (int v = 0; v < n; v++) {
            if (removed[v]) continue;
            if (deg[v] < min_d) { min_d = deg[v]; min_v = v; }
        }
        if (min_v < 0) break;
        if (min_d > degeneracy) degeneracy = min_d;
        removed[min_v] = true;
        for (int j = 1; j <= g->adj_list[min_v][0]; j++) {
            int nb = g->adj_list[min_v][j];
            if (!removed[nb]) deg[nb]--;
        }
    }
    free(removed); free(deg);
    return degeneracy;
}

/* Print graph statistics relevant to parameterized complexity */
void pg_print_stats(const ParamGraph* g) {
    if (!g) { printf("NULL graph\n"); return; }
    printf("Graph Stats: n=%d m=%d max_d=%d min_d=%d\n",
           g->n, g->m, g->max_degree, g->min_degree);
    int match = pg_maximum_matching_size(g);
    int degen = pg_degeneracy(g);
    printf("  Matching size: %d (lower bound for VC)\n", match);
    printf("  Degeneracy: %d (upper bound for treewidth)\n", degen);
    printf("  Density: %.3f\n", (double)(2 * g->m) / (g->n * (g->n - 1.0)));
    printf("  Is bipartite: %s\n", g->is_bipartite ? "yes" : "no");
    FPTComplexityClass vc_class = fpt_class_of(PROBLEM_VERTEX_COVER);
    printf("  VC is: %s (solution-size param)\n", fpt_class_name(vc_class));
}
