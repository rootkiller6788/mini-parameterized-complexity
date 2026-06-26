#include "treewidth.h"
#include "tw_graph_utils.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* Graph Generation (L6) */

TWGraph* twg_create_random(int n, double p) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    srand((unsigned)time(NULL));
    for (int u = 0; u < n; u++) for (int v = u + 1; v < n; v++)
        if ((double)rand() / RAND_MAX < p) twg_add_edge(g, u, v);
    return g;
}

TWGraph* twg_create_tree(int n) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    srand((unsigned)time(NULL));
    for (int i = 1; i < n; i++) { int parent = rand() % i; twg_add_edge(g, parent, i); }
    return g;
}

TWGraph* twg_create_grid(int rows, int cols) {
    int n = rows * cols; TWGraph* g = twg_create(n); if (!g) return NULL;
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
        int v = r * cols + c;
        if (c + 1 < cols) twg_add_edge(g, v, v + 1);
        if (r + 1 < rows) twg_add_edge(g, v, v + cols);
    }
    return g;
}

TWGraph* twg_create_complete(int n) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    for (int u = 0; u < n; u++) for (int v = u + 1; v < n; v++) twg_add_edge(g, u, v);
    return g;
}

TWGraph* twg_create_cycle(int n) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    for (int i = 0; i < n; i++) twg_add_edge(g, i, (i + 1) % n);
    return g;
}

TWGraph* twg_create_path(int n) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    for (int i = 0; i < n - 1; i++) twg_add_edge(g, i, i + 1);
    return g;
}

TWGraph* twg_create_complete_bipartite(int a, int b) {
    TWGraph* g = twg_create(a + b); if (!g) return NULL;
    for (int u = 0; u < a; u++) for (int v = a; v < a + b; v++) twg_add_edge(g, u, v);
    return g;
}

TWGraph* twg_create_from_edges(int n, int* eu, int* ev, int m) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    for (int i = 0; i < m; i++) twg_add_edge(g, eu[i], ev[i]);
    return g;
}

/* L2: Graph Properties */

static void dfs_visit(const TWGraph* g, int v, bool* visited) {
    visited[v] = true;
    for (int j = 0; j < g->adj_list_sizes[v]; j++) {
        int u = g->adj_lists[v][j];
        if (!visited[u]) dfs_visit(g, u, visited);
    }
}

bool twg_is_connected(const TWGraph* g) {
    if (!g || g->n == 0) return true;
    bool* visited = calloc(g->n, sizeof(bool));
    dfs_visit(g, 0, visited);
    for (int i = 0; i < g->n; i++) if (!visited[i]) { free(visited); return false; }
    free(visited); return true;
}

bool twg_is_chordal(const TWGraph* g) {
    if (!g || g->n <= 2) return true;
    int* order = twg_perfect_elimination_ordering(g);
    if (!order) return false;
    int* pos = malloc(g->n * sizeof(int));
    for (int i = 0; i < g->n; i++) pos[order[i]] = i;
    for (int i = 0; i < g->n; i++) {
        int v = order[i]; int earlier[128]; int ec = 0;
        for (int j = 0; j < g->adj_list_sizes[v] && ec < 128; j++) {
            int u = g->adj_lists[v][j];
            if (pos[u] < i) earlier[ec++] = u;
        }
        for (int a = 0; a < ec; a++) for (int b = a + 1; b < ec; b++)
            if (!twg_has_edge(g, earlier[a], earlier[b])) { free(pos); free(order); return false; }
    }
    free(pos); free(order); return true;
}

int twg_max_clique_lower(const TWGraph* g) {
    if (!g || g->n == 0) return 0;
    int mc = 1;
    for (int v = 0; v < g->n; v++) {
        bool* inc = calloc(g->n, sizeof(bool)); inc[v] = true; int cs = 1;
        for (int j = 0; j < g->adj_list_sizes[v]; j++) {
            int u = g->adj_lists[v][j]; bool ok = true;
            for (int w = 0; w < g->n && ok; w++)
                if (inc[w] && w != u && !g->adj[u][w]) ok = false;
            if (ok) { inc[u] = true; cs++; }
        }
        if (cs > mc) mc = cs; free(inc);
    }
    return mc;
}

int twg_degeneracy(const TWGraph* g) {
    if (!g || g->n == 0) return 0;
    int* deg = malloc(g->n * sizeof(int)); bool* rem = calloc(g->n, sizeof(bool));
    for (int i = 0; i < g->n; i++) deg[i] = g->degrees[i];
    int d = 0;
    for (int s = 0; s < g->n; s++) {
        int mv = -1, md = g->n + 1;
        for (int v = 0; v < g->n; v++) if (!rem[v] && deg[v] < md) { md = deg[v]; mv = v; }
        if (mv < 0) break;
        if (md > d) d = md; rem[mv] = true;
        for (int j = 0; j < g->adj_list_sizes[mv]; j++) {
            int u = g->adj_lists[mv][j];
            if (!rem[u]) deg[u]--;
        }
    }
    free(deg); free(rem); return d;
}

bool twg_is_bipartite(const TWGraph* g) {
    if (!g || g->n == 0) return true;
    int* color = malloc(g->n * sizeof(int));
    for (int i = 0; i < g->n; i++) color[i] = -1;
    for (int s = 0; s < g->n; s++) {
        if (color[s] >= 0) continue;
        int* q = malloc(g->n * sizeof(int)); int qh = 0, qt = 0;
        q[qt++] = s; color[s] = 0;
        while (qh < qt) {
            int u = q[qh++];
            for (int j = 0; j < g->adj_list_sizes[u]; j++) {
                int v = g->adj_lists[u][j];
                if (color[v] < 0) { color[v] = 1 - color[u]; q[qt++] = v; }
                else if (color[v] == color[u]) { free(q); free(color); return false; }
            }
        }
        free(q);
    }
    free(color); return true;
}

/* L3: Graph Operations */

TWGraph* twg_induced_subgraph(const TWGraph* g, const bool* included) {
    if (!g || !included) return NULL;
    int* map = malloc(g->n * sizeof(int)); int nn = 0;
    for (int v = 0; v < g->n; v++) map[v] = included[v] ? nn++ : -1;
    TWGraph* h = twg_create(nn); if (!h) { free(map); return NULL; }
    for (int u = 0; u < g->n; u++) {
        if (!included[u]) continue;
        for (int j = 0; j < g->adj_list_sizes[u]; j++) {
            int v = g->adj_lists[u][j];
            if (u < v && included[v]) twg_add_edge(h, map[u], map[v]);
        }
    }
    free(map); return h;
}

TWGraph* twg_contract_edge(const TWGraph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n || v >= g->n) return NULL;
    if (!twg_has_edge(g, u, v)) return NULL;
    int nn = g->n - 1; TWGraph* h = twg_create(nn); if (!h) return NULL;
    for (int a = 0; a < g->n; a++) {
        if (a == v) continue; int ma = (a > v) ? a - 1 : a;
        for (int j = 0; j < g->adj_list_sizes[a]; j++) {
            int b = g->adj_lists[a][j]; if (b == v) continue;
            int mb = (b > v) ? b - 1 : b;
            if (ma < mb) twg_add_edge(h, ma, mb);
        }
    }
    return h;
}

TWGraph* twg_complement(const TWGraph* g) {
    if (!g) return NULL;
    TWGraph* c = twg_create(g->n); if (!c) return NULL;
    for (int u = 0; u < g->n; u++) for (int v = u + 1; v < g->n; v++)
        if (!twg_has_edge(g, u, v)) twg_add_edge(c, u, v);
    return c;
}

TWGraph* twg_line_graph(const TWGraph* g) {
    if (!g || g->m == 0) return twg_create(0);
    int* eu = malloc(g->m * sizeof(int)), *ev = malloc(g->m * sizeof(int));
    int ei = 0;
    for (int u = 0; u < g->n; u++) for (int j = 0; j < g->adj_list_sizes[u]; j++) {
        int v = g->adj_lists[u][j]; if (u < v) { eu[ei] = u; ev[ei] = v; ei++; }
    }
    TWGraph* lg = twg_create(g->m); if (!lg) { free(eu); free(ev); return NULL; }
    for (int i = 0; i < g->m; i++) for (int j = i + 1; j < g->m; j++)
        if (eu[i] == eu[j] || eu[i] == ev[j] || ev[i] == eu[j] || ev[i] == ev[j])
            twg_add_edge(lg, i, j);
    free(eu); free(ev); return lg;
}

/* L5: Decomposition Helpers */

int* twg_perfect_elimination_ordering(const TWGraph* g) {
    if (!g || g->n == 0) return NULL;
    int* wgt = calloc(g->n, sizeof(int));
    bool* sel = calloc(g->n, sizeof(bool));
    int* order = malloc(g->n * sizeof(int));
    for (int s = g->n - 1; s >= 0; s--) {
        int bv = -1, bw = -1;
        for (int v = 0; v < g->n; v++) if (!sel[v] && wgt[v] > bw) { bw = wgt[v]; bv = v; }
        if (bv < 0) break;
        order[s] = bv; sel[bv] = true;
        for (int j = 0; j < g->adj_list_sizes[bv]; j++) {
            int u = g->adj_lists[bv][j];
            if (!sel[u]) wgt[u]++;
        }
    }
    free(wgt); free(sel); return order;
}

TreeDecomposition* twg_chordal_to_treewidth(const TWGraph* g) {
    if (!g || !twg_is_chordal(g)) return NULL;
    TreeDecomposition* td = td_create();
    td->n_vertices = g->n; td->width = tw_lb_max_clique(g);
    int* bag = malloc(g->n * sizeof(int));
    for (int i = 0; i < g->n; i++) bag[i] = i;
    td->root = td_create_node(td, bag, g->n, TD_LEAF);
    free(bag); return td;
}

TreeDecomposition* twg_tree_to_decomposition(const TWGraph* g) {
    if (!g) return NULL;
    TreeDecomposition* td = td_create();
    td->n_vertices = g->n; td->width = 1;
    if (g->n == 0) return td;
    int* parent = malloc(g->n * sizeof(int));
    for (int i = 0; i < g->n; i++) parent[i] = -1;
    bool* vis = calloc(g->n, sizeof(bool));
    int* q = malloc(g->n * sizeof(int));
    int qh = 0, qt = 0; q[qt++] = 0; vis[0] = true;
    while (qh < qt) {
        int u = q[qh++];
        for (int j = 0; j < g->adj_list_sizes[u]; j++) {
            int v = g->adj_lists[u][j];
            if (!vis[v]) { vis[v] = true; parent[v] = u; q[qt++] = v; }
        }
    }
    free(vis); free(q);
    for (int v = 1; v < g->n; v++) {
        int bag[2]; bag[0] = v; bag[1] = parent[v];
        td_create_node(td, bag, 2, TD_LEAF);
    }
    if (g->n > 0) { int bag[1]; bag[0] = 0; td_create_node(td, bag, 1, TD_LEAF); }
    for (int i = 1; i < td->num_nodes; i++)
        td_add_child(td->all_nodes[0], td->all_nodes[i]);
    free(parent); return td;
}

int twg_connected_components(const TWGraph* g, int* comp_ids) {
    if (!g || !comp_ids) return -1;
    for (int i = 0; i < g->n; i++) comp_ids[i] = -1;
    int nc = 0;
    for (int s = 0; s < g->n; s++) {
        if (comp_ids[s] >= 0) continue;
        int* stk = malloc(g->n * sizeof(int)); int top = 0;
        stk[top++] = s; comp_ids[s] = nc;
        while (top > 0) {
            int u = stk[--top];
            for (int j = 0; j < g->adj_list_sizes[u]; j++) {
                int v = g->adj_lists[u][j];
                if (comp_ids[v] < 0) { comp_ids[v] = nc; stk[top++] = v; }
            }
        }
        free(stk); nc++;
    }
    return nc;
}

void tw_graph_utils_print_info(void) {
    printf("=== Graph Utilities for Treewidth ===\n");
    printf("Generation: G(n,p), tree, grid, Kn, Cn, Pn, Ka,b\n");
    printf("Properties: connected, chordal (MCS), bipartite\n");
    printf("            degeneracy d(G), max-clique lower bound\n");
    printf("Operations: induced subgraph, contract, complement\n");
    printf("            line graph L(G)\n");
    printf("Decomposition: PEO via MCS, chordal-to-TD, tree-to-TD\n");
    printf("               connected components (DFS)\n");
}

TWGraph* twg_create_wheel(int n) {
    TWGraph* g = twg_create(n); if (!g) return NULL;
    for (int i = 1; i < n; i++) { twg_add_edge(g, 0, i); twg_add_edge(g, i, (i % (n-1)) + 1); }
    return g;
}

TWGraph* twg_create_petersen(void) {
    TWGraph* g = twg_create(10); if (!g) return NULL;
    int edges[][2] = {{0,1},{1,2},{2,3},{3,4},{4,0},{5,6},{6,7},{7,8},{8,9},{9,5},{0,5},{1,7},{2,9},{3,6},{4,8}};
    for (int i = 0; i < 15; i++) twg_add_edge(g, edges[i][0], edges[i][1]);
    return g;
}

TWGraph* twg_subdivide_edge(const TWGraph* g, int u, int v) {
    if (!g || !twg_has_edge(g, u, v)) return NULL;
    int nn = g->n + 1; TWGraph* h = twg_create(nn); if (!h) return NULL;
    for (int a = 0; a < g->n; a++)
        for (int j = 0; j < g->adj_list_sizes[a]; j++) {
            int b = g->adj_lists[a][j];
            if (a < b && !(a == u && b == v) && !(a == v && b == u))
                twg_add_edge(h, a, b);
        }
    int w = g->n; twg_add_edge(h, u, w); twg_add_edge(h, w, v);
    return h;
}

bool twg_is_triangle_free(const TWGraph* g) {
    if (!g || g->n < 3) return true;
    for (int u = 0; u < g->n; u++)
        for (int j = 0; j < g->adj_list_sizes[u]; j++) {
            int v = g->adj_lists[u][j]; if (v <= u) continue;
            for (int k = j + 1; k < g->adj_list_sizes[u]; k++) {
                int w = g->adj_lists[u][k]; if (w <= u) continue;
                if (twg_has_edge(g, v, w)) return false;
            }
        }
    return true;
}

int twg_diameter(const TWGraph* g) {
    if (!g || g->n == 0) return 0;
    int dmax = 0;
    for (int s = 0; s < g->n && s < 5; s++) {
        int* dist = malloc(g->n * sizeof(int));
        for (int i = 0; i < g->n; i++) dist[i] = -1;
        int* q = malloc(g->n * sizeof(int)); int qh = 0, qt = 0;
        q[qt++] = s; dist[s] = 0;
        while (qh < qt) {
            int u = q[qh++];
            for (int j = 0; j < g->adj_list_sizes[u]; j++) {
                int v = g->adj_lists[u][j];
                if (dist[v] < 0) { dist[v] = dist[u] + 1; if (dist[v] > dmax) dmax = dist[v]; q[qt++] = v; }
            }
        }
        free(dist); free(q);
    }
    return dmax;
}
