#include "kernelization.h"
#include "kernel_graph.h"
#include <string.h>
#include <stdlib.h>
#include <limits.h>

Hypergraph* hg_create(int universe, int max_edges, int max_size) {
    if (universe <= 0 || max_edges <= 0 || max_size <= 0) return NULL;
    Hypergraph* hg = calloc(1, sizeof(Hypergraph));
    if (!hg) return NULL;
    hg->universe_size = universe;
    hg->max_edge_size = max_size;
    hg->max_edges_alloc = max_edges;
    hg->num_edges = 0;
    hg->edges = malloc(max_edges * sizeof(int*));
    hg->element_freq = calloc(universe, sizeof(int));
    hg->element_hit = calloc(universe, sizeof(bool));
    if (!hg->edges || !hg->element_freq || !hg->element_hit) {
        hg_free(hg); return NULL;
    }
    for (int i = 0; i < max_edges; i++) {
        hg->edges[i] = calloc(max_size + 1, sizeof(int));
        if (!hg->edges[i]) {
            for (int j = 0; j < i; j++) free(hg->edges[j]);
            hg_free(hg); return NULL;
        }
    }
    return hg;
}
void hg_free(Hypergraph* hg) {
    if (!hg) return;
    if (hg->edges) {
        /* Free all pre-allocated edge slots */
        for (int i = 0; i < hg->max_edges_alloc; i++)
            free(hg->edges[i]);
        free(hg->edges);
    }
    free(hg->element_freq);
    free(hg->element_hit);
    free(hg);
}

int hg_add_edge(Hypergraph* hg, int* elements, int size) {
    if (!hg || !elements || size <= 0 || size > hg->max_edge_size) return -1;
    if (hg->num_edges >= hg->max_edges_alloc) return -1;
    hg->edges[hg->num_edges][0] = size;
    for (int i = 0; i < size; i++) {
        int elem = elements[i];
        if (elem < 0 || elem >= hg->universe_size) return -1;
        hg->edges[hg->num_edges][i + 1] = elem;
    }
    hg->num_edges++;
    return hg->num_edges - 1;
}

void hg_compute_frequencies(Hypergraph* hg) {
    if (!hg) return;
    memset(hg->element_freq, 0, hg->universe_size * sizeof(int));
    for (int e = 0; e < hg->num_edges; e++) {
        int esz = hg->edges[e][0];
        for (int i = 1; i <= esz; i++)
            hg->element_freq[hg->edges[e][i]]++;
    }
}

bool hg_contains_edge(const Hypergraph* hg, const int* elements, int size) {
    if (!hg || !elements) return false;
    for (int e = 0; e < hg->num_edges; e++) {
        if (hg->edges[e][0] != size) continue;
        bool match = true;
        for (int i = 0; i < size; i++) {
            bool found = false;
            for (int j = 1; j <= size; j++)
                if (hg->edges[e][j] == elements[i]) { found = true; break; }
            if (!found) { match = false; break; }
        }
        if (match) return true;
    }
    return false;
}

void hg_print(const Hypergraph* hg) {
    if (!hg) { printf("Hypergraph(NULL)\n"); return; }
    printf("Hypergraph: |V|=%d |E|=%d max_edge=%d\n",
           hg->universe_size, hg->num_edges, hg->max_edge_size);
    int show = hg->num_edges < 20 ? hg->num_edges : 20;
    for (int e = 0; e < show; e++) {
        printf("  e%d: {", e);
        int esz = hg->edges[e][0];
        for (int i = 1; i <= esz; i++)
            printf("%d%s", hg->edges[e][i], i < esz ? "," : "");
        printf("}\n");
    }
    if (hg->num_edges > 20) printf("  ... (%d more edges)\n", hg->num_edges - 20);
}

int hg_hit_count(const Hypergraph* hg) {
    if (!hg) return 0;
    int cnt = 0;
    for (int v = 0; v < hg->universe_size; v++)
        if (hg->element_hit[v]) cnt++;
    return cnt;
}

bool hg_is_hit(const Hypergraph* hg, const int* hitting_set, int hs_size) {
    if (!hg || !hitting_set) return false;
    for (int e = 0; e < hg->num_edges; e++) {
        bool hit = false;
        int esz = hg->edges[e][0];
        for (int i = 1; i <= esz; i++) {
            for (int j = 0; j < hs_size; j++) {
                if (hg->edges[e][i] == hitting_set[j]) { hit = true; break; }
            }
            if (hit) break;
        }
        if (!hit) return false;
    }
    return true;
}

/* ============================================================================
 * L3: Bipartite Graph Construction and Operations
 * ============================================================================ */

BipartiteGraph* bg_create(int left, int right) {
    if (left <= 0 || right <= 0) return NULL;
    BipartiteGraph* bg = calloc(1, sizeof(BipartiteGraph));
    if (!bg) return NULL;
    bg->left_size = left;
    bg->right_size = right;
    bg->total_vertices = left + right;
    bg->adj = malloc(left * sizeof(int*));
    bg->left_degree = calloc(left, sizeof(int));
    bg->right_degree = calloc(right, sizeof(int));
    if (!bg->adj || !bg->left_degree || !bg->right_degree) {
        bg_free(bg); return NULL;
    }
    for (int i = 0; i < left; i++) {
        bg->adj[i] = calloc(right, sizeof(int));
        if (!bg->adj[i]) { bg_free(bg); return NULL; }
    }
    return bg;
}

void bg_free(BipartiteGraph* bg) {
    if (!bg) return;
    if (bg->adj) {
        for (int i = 0; i < bg->left_size; i++) free(bg->adj[i]);
        free(bg->adj);
    }
    free(bg->left_degree);
    free(bg->right_degree);
    free(bg);
}

void bg_add_edge(BipartiteGraph* bg, int l, int r) {
    if (!bg || l < 0 || l >= bg->left_size || r < 0 || r >= bg->right_size) return;
    if (bg->adj[l][r]) return;
    bg->adj[l][r] = 1;
    bg->left_degree[l]++;
    bg->right_degree[r]++;
}

void bg_compute_degrees(BipartiteGraph* bg) {
    if (!bg) return;
    memset(bg->left_degree, 0, bg->left_size * sizeof(int));
    memset(bg->right_degree, 0, bg->right_size * sizeof(int));
    for (int l = 0; l < bg->left_size; l++)
        for (int r = 0; r < bg->right_size; r++)
            if (bg->adj[l][r]) {
                bg->left_degree[l]++;
                bg->right_degree[r]++;
            }
}

/* Hopcroft-Karp maximum bipartite matching. Complexity: O(E * sqrt(V)).
 * Reference: Hopcroft & Karp (1973), "An n^(5/2) algorithm for maximum
 *            matchings in bipartite graphs", SIAM J. Comput. */
static bool hk_bfs(BipartiteGraph* bg, int* matchL, int* matchR, int* dist) {
    int* queue = malloc(bg->left_size * sizeof(int));
    int qh = 0, qt = 0;
    for (int l = 0; l < bg->left_size; l++) {
        if (matchL[l] < 0) { dist[l] = 0; queue[qt++] = l; }
        else dist[l] = INT_MAX;
    }
    bool path_found = false;
    while (qh < qt) {
        int l = queue[qh++];
        for (int r = 0; r < bg->right_size; r++) {
            if (!bg->adj[l][r]) continue;
            int next_l = matchR[r];
            if (next_l >= 0 && dist[next_l] == INT_MAX) {
                dist[next_l] = dist[l] + 1;
                queue[qt++] = next_l;
            } else if (next_l < 0) {
                path_found = true;
            }
        }
    }
    free(queue);
    return path_found;
}

static bool hk_dfs(BipartiteGraph* bg, int l, int* matchL, int* matchR, int* dist) {
    for (int r = 0; r < bg->right_size; r++) {
        if (!bg->adj[l][r]) continue;
        int next_l = matchR[r];
        if (next_l < 0 || (dist[next_l] == dist[l] + 1
            && hk_dfs(bg, next_l, matchL, matchR, dist))) {
            matchL[l] = r; matchR[r] = l;
            return true;
        }
    }
    dist[l] = INT_MAX;
    return false;
}

int bg_max_matching(BipartiteGraph* bg, int* matchL, int* matchR) {
    if (!bg || !matchL || !matchR) return 0;
    for (int i = 0; i < bg->left_size; i++) matchL[i] = -1;
    for (int i = 0; i < bg->right_size; i++) matchR[i] = -1;
    int* dist = malloc(bg->left_size * sizeof(int));
    int matching = 0;
    while (hk_bfs(bg, matchL, matchR, dist)) {
        for (int l = 0; l < bg->left_size; l++)
            if (matchL[l] < 0 && hk_dfs(bg, l, matchL, matchR, dist))
                matching++;
    }
    free(dist);
    return matching;
}

/* Konig's Theorem (1931): In bipartite graphs, size of minimum vertex cover
 * equals size of maximum matching. This constructs the minimum vertex
 * cover from a maximum matching via alternating paths. */
int bg_min_vertex_cover(BipartiteGraph* bg, int* coverL, int* coverR) {
    if (!bg || !coverL || !coverR) return 0;
    int* matchL = malloc(bg->left_size * sizeof(int));
    int* matchR = malloc(bg->right_size * sizeof(int));
    bg_max_matching(bg, matchL, matchR);

    bool* visitedL = calloc(bg->left_size, sizeof(bool));
    bool* visitedR = calloc(bg->right_size, sizeof(bool));
    int* queue = malloc(bg->total_vertices * sizeof(int));
    int qh = 0, qt = 0;

    for (int l = 0; l < bg->left_size; l++)
        if (matchL[l] < 0) { visitedL[l] = true; queue[qt++] = l; }

    while (qh < qt) {
        int v = queue[qh++];
        if (v < bg->left_size) {
            for (int r = 0; r < bg->right_size; r++)
                if (bg->adj[v][r] && matchL[v] != r && !visitedR[r]) {
                    visitedR[r] = true;
                    queue[qt++] = bg->left_size + r;
                }
        } else {
            int r = v - bg->left_size;
            if (matchR[r] >= 0 && !visitedL[matchR[r]]) {
                visitedL[matchR[r]] = true;
                queue[qt++] = matchR[r];
            }
        }
    }

    int cov_size = 0;
    for (int l = 0; l < bg->left_size; l++) {
        coverL[l] = !visitedL[l] ? 1 : 0;
        if (coverL[l]) cov_size++;
    }
    for (int r = 0; r < bg->right_size; r++) {
        coverR[r] = visitedR[r] ? 1 : 0;
        if (coverR[r]) cov_size++;
    }

    free(matchL); free(matchR);
    free(visitedL); free(visitedR); free(queue);
    return cov_size;
}

bool bg_find_crown(BipartiteGraph* bg, int* head_size, int** head_set,
                   int* crown_size, int** crown_set) {
    if (!bg) return false;
    int* coverL = calloc(bg->left_size, sizeof(int));
    int* coverR = calloc(bg->right_size, sizeof(int));
    bg_min_vertex_cover(bg, coverL, coverR);

    int hs = 0, cs = 0;
    for (int l = 0; l < bg->left_size; l++) if (coverL[l]) hs++;
    for (int r = 0; r < bg->right_size; r++) if (coverR[r]) cs++;

    if (hs == 0 || cs == 0) { free(coverL); free(coverR); return false; }
    *head_set = malloc(hs * sizeof(int));
    *crown_set = malloc(cs * sizeof(int));
    int hi = 0, ci = 0;
    for (int l = 0; l < bg->left_size; l++)
        if (coverL[l]) (*head_set)[hi++] = l;
    for (int r = 0; r < bg->right_size; r++)
        if (coverR[r]) (*crown_set)[ci++] = r;

    *head_size = hs; *crown_size = cs;
    free(coverL); free(coverR);
    return true;
}

/* ============================================================================
 * L3: Greedy Maximal Matching for General Graphs
 * ============================================================================
 * A maximal matching cannot be extended. It serves as a 2-approximation
 * for Vertex Cover and provides the critical lower bound:
 *   if |maximal_matching| > k, then (G,k) is a NO instance.
 * ============================================================================ */

Matching* match_greedy(const KernelGraph* g) {
    if (!g) return NULL;
    Matching* m = calloc(1, sizeof(Matching));
    if (!m) return NULL;
    m->match = malloc(g->n * sizeof(int));
    m->matched = calloc(g->n, sizeof(bool));
    if (!m->match || !m->matched) { match_free(m); return NULL; }
    for (int i = 0; i < g->n; i++) m->match[i] = -1;
    for (int u = 0; u < g->n; u++) {
        if (!g->active[u] || m->matched[u]) continue;
        for (int j = 1; j <= g->adj_list[u][0]; j++) {
            int v = g->adj_list[u][j];
            if (!g->active[v] || m->matched[v]) continue;
            m->match[u] = v; m->match[v] = u;
            m->matched[u] = m->matched[v] = true;
            m->size++; break;
        }
    }
    return m;
}

/* Improved greedy: sort vertices by increasing degree for a larger matching.
 * This gives a better lower bound for kernelization. */
Matching* match_maximal_approx(const KernelGraph* g) {
    if (!g) return NULL;
    Matching* m = calloc(1, sizeof(Matching));
    if (!m) return NULL;
    m->match = malloc(g->n * sizeof(int));
    m->matched = calloc(g->n, sizeof(bool));
    if (!m->match || !m->matched) { match_free(m); return NULL; }
    for (int i = 0; i < g->n; i++) m->match[i] = -1;

    typedef struct { int v, deg; } VD;
    VD* order = malloc(g->n * sizeof(VD));
    int cnt = 0;
    for (int v = 0; v < g->n; v++)
        if (g->active[v]) { order[cnt].v = v; order[cnt].deg = g->degrees[v]; cnt++; }
    for (int i = 1; i < cnt; i++) {
        VD key = order[i];
        int j = i - 1;
        while (j >= 0 && order[j].deg > key.deg) {
            order[j + 1] = order[j]; j--;
        }
        order[j + 1] = key;
    }
    for (int i = 0; i < cnt; i++) {
        int u = order[i].v;
        if (m->matched[u]) continue;
        for (int j = 1; j <= g->adj_list[u][0]; j++) {
            int v = g->adj_list[u][j];
            if (!g->active[v] || m->matched[v]) continue;
            m->match[u] = v; m->match[v] = u;
            m->matched[u] = m->matched[v] = true;
            m->size++; break;
        }
    }
    free(order);
    return m;
}

void match_free(Matching* m) {
    if (!m) return;
    free(m->match); free(m->matched); free(m);
}

void match_print(const Matching* m) {
    if (!m) return;
    printf("Matching: size=%d\n", m->size);
    int printed = 0;
    for (int i = 0; i < 10000 && m->match && printed < 10; i++) {
        if (m->match[i] > i) {
            printf("  %d-%d\n", i, m->match[i]);
            printed++;
        }
    }
    if (printed < m->size) printf("  ... (%d more)\n", m->size - printed);
}

/* ============================================================================
 * L3: Kernel Graph Advanced Operations
 * ============================================================================ */

KernelGraph* kg_induced_subgraph(const KernelGraph* g, const int* vertices, int nv) {
    if (!g || !vertices || nv <= 0) return NULL;
    KernelGraph* sub = kg_create(nv);
    if (!sub) return NULL;
    for (int i = 0; i < nv; i++) {
        sub->vertex_label[i] = g->vertex_label[vertices[i]];
        for (int j = i + 1; j < nv; j++) {
            int u = vertices[i], v = vertices[j];
            if (g->adj[u][v]) kg_add_edge(sub, i, j);
        }
    }
    kg_compute_degrees(sub);
    return sub;
}

int kg_find_vertex_by_label(const KernelGraph* g, int label) {
    if (!g) return -1;
    for (int i = 0; i < g->n; i++)
        if (g->active[i] && g->vertex_label[i] == label) return i;
    return -1;
}

/* Merge vertices u and v: combine into one vertex with union of neighborhoods.
 * Critical for reduction rules in Feedback Vertex Set kernelization. */
void kg_merge_vertices(KernelGraph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n || v >= g->n) return;
    if (!g->active[u] || !g->active[v]) return;
    for (int j = 1; j <= g->adj_list[v][0]; j++) {
        int nb = g->adj_list[v][j];
        if (nb != u && g->active[nb]) kg_add_edge(g, u, nb);
    }
    kg_remove_vertex(g, v);
}

/* Contract edge uv: remove u,v; add new vertex with N(u) U N(v) \ {u,v}.
 * Key operation for graph minor theory and treewidth-based kernelization. */
void kg_contract_edge(KernelGraph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n || v >= g->n) return;
    if (!g->active[u] || !g->active[v] || !g->adj[u][v]) return;

    int* neighbors = malloc(g->n * sizeof(int));
    int nc = 0;
    for (int j = 1; j <= g->adj_list[u][0]; j++) {
        int nb = g->adj_list[u][j];
        if (nb != v && g->active[nb]) neighbors[nc++] = nb;
    }
    for (int j = 1; j <= g->adj_list[v][0]; j++) {
        int nb = g->adj_list[v][j];
        if (nb == u || !g->active[nb]) continue;
        bool seen = false;
        for (int k = 0; k < nc; k++)
            if (neighbors[k] == nb) { seen = true; break; }
        if (!seen) neighbors[nc++] = nb;
    }
    kg_remove_vertex(g, v); kg_remove_vertex(g, u);
    g->active[u] = true; g->adj_list[u][0] = 0;
    for (int i = 0; i < nc; i++) kg_add_edge(g, u, neighbors[i]);
    kg_compute_degrees(g);
    free(neighbors);
}

/* Check if graph contains a triangle. Triangle-free graphs allow simpler
 * kernelization: if max-degree <= 2 and triangle-free, graph is collection
 * of paths and cycles. */
bool kg_has_triangle(const KernelGraph* g) {
    if (!g) return false;
    for (int u = 0; u < g->n; u++) {
        if (!g->active[u]) continue;
        for (int i = 1; i <= g->adj_list[u][0]; i++) {
            int v = g->adj_list[u][i];
            if (v < u || !g->active[v]) continue;
            for (int j = i + 1; j <= g->adj_list[u][0]; j++) {
                int w = g->adj_list[u][j];
                if (!g->active[w]) continue;
                if (g->adj[v][w]) return true;
            }
        }
    }
    return false;
}

/* Count true twin pairs (vertices with identical closed neighborhoods).
 * True twins can be safely reduced: if u,v are true twins, delete v
 * and double the weight of u (for weighted vertex cover). */
int kg_twin_count(const KernelGraph* g) {
    if (!g) return 0;
    int twins = 0;
    for (int u = 0; u < g->n; u++) {
        if (!g->active[u]) continue;
        for (int v = u + 1; v < g->n; v++) {
            if (!g->active[v]) continue;
            bool same = true;
            for (int w = 0; w < g->n; w++) {
                if (!g->active[w]) continue;
                int au = g->adj[u][w] || (u == w);
                int av = g->adj[v][w] || (v == w);
                if (au != av) { same = false; break; }
            }
            if (same) twins++;
        }
    }
    return twins;
}