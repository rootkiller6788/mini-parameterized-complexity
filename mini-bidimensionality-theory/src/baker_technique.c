
#include "baker_technique.h"

BFSLayers* baker_bfs_layers(const Graph* g, int start) {
    if (!g || start < 0 || start >= g->n) return NULL;
    BFSLayers* bl = (BFSLayers*)calloc(1, sizeof(BFSLayers));
    if (!bl) return NULL;
    bl->n = g->n;
    bl->layer = (int*)malloc(g->n * sizeof(int));
    for (int i = 0; i < g->n; i++) bl->layer[i] = -1;
    bl->layer[start] = 0;

    int* queue = (int*)malloc(g->n * sizeof(int));
    int front = 0, back = 0;
    queue[back++] = start;

    while (front < back) {
        int v = queue[front++];
        for (int u = 0; u < g->n; u++) {
            if (g->adj[v][u] && bl->layer[u] < 0) {
                bl->layer[u] = bl->layer[v] + 1;
                queue[back++] = u;
            }
        }
    }

    bl->max_layer = 0;
    for (int i = 0; i < g->n; i++)
        if (bl->layer[i] > bl->max_layer) bl->max_layer = bl->layer[i];
    bl->n_layers = bl->max_layer + 1;

    bl->layer_size = (int*)calloc(bl->n_layers, sizeof(int));
    for (int i = 0; i < g->n; i++)
        if (bl->layer[i] >= 0) bl->layer_size[bl->layer[i]]++;

    bl->layer_vertices = (int**)malloc(bl->n_layers * sizeof(int*));
    int* ptrs = (int*)calloc(bl->n_layers, sizeof(int));
    for (int l = 0; l < bl->n_layers; l++)
        bl->layer_vertices[l] = (int*)malloc(bl->layer_size[l] * sizeof(int));
    for (int i = 0; i < g->n; i++) {
        int l = bl->layer[i];
        if (l >= 0) bl->layer_vertices[l][ptrs[l]++] = i;
    }
    free(ptrs); free(queue);
    return bl;
}

void baker_bfs_free(BFSLayers* bl) {
    if (!bl) return;
    if (bl->layer_vertices) {
        for (int i = 0; i < bl->n_layers; i++) free(bl->layer_vertices[i]);
        free(bl->layer_vertices);
    }
    free(bl->layer_size);
    free(bl->layer);
    free(bl);
}

BakerSubgraph* baker_decompose(const Graph* g, const BFSLayers* bl, int ell, int shift) {
    if (!g || !bl || ell < 1) return NULL;
    BakerSubgraph* bs = (BakerSubgraph*)calloc(1, sizeof(BakerSubgraph));
    if (!bs) return NULL;

    int* keep = (int*)calloc(g->n, sizeof(int));
    for (int v = 0; v < g->n; v++) {
        int l = bl->layer[v];
        if (l < 0) continue;
        if ((l % ell) != shift) keep[v] = 1;
    }

    int* comp = (int*)calloc(g->n, sizeof(int));
    for (int i = 0; i < g->n; i++) comp[i] = -1;
    int nc = 0;

    for (int v = 0; v < g->n; v++) {
        if (!keep[v] || comp[v] >= 0) continue;
        int* q = (int*)malloc(g->n * sizeof(int));
        int f = 0, b = 0;
        q[b++] = v; comp[v] = nc;
        while (f < b) {
            int w = q[f++];
            for (int u = 0; u < g->n; u++) {
                if (keep[u] && g->adj[w][u] && comp[u] < 0) {
                    comp[u] = nc; q[b++] = u;
                }
            }
        }
        free(q);
        nc++;
    }
    bs->n_components = nc;
    bs->component_id = comp;

    bs->components = (Graph**)malloc(nc * sizeof(Graph*));
    int* local_id = (int*)malloc(g->n * sizeof(int));
    for (int c = 0; c < nc; c++) {
        int cnt = 0;
        for (int v = 0; v < g->n; v++)
            if (comp[v] == c) local_id[v] = cnt++;
        bs->components[c] = graph_create(cnt, 0);
        for (int v = 0; v < g->n; v++) {
            if (comp[v] != c) continue;
            for (int u = v+1; u < g->n; u++) {
                if (comp[u] == c && g->adj[v][u])
                    graph_add_edge(bs->components[c], local_id[v], local_id[u]);
            }
        }
    }
    free(local_id); free(keep);

    bs->tds = (TreeDecomposition**)malloc(nc * sizeof(TreeDecomposition*));
    for (int c = 0; c < nc; c++)
        bs->tds[c] = td_create_from_elimination(bs->components[c], bs->components[c]->n);

    return bs;
}

void baker_subgraph_free(BakerSubgraph* bs) {
    if (!bs) return;
    if (bs->components) {
        for (int i = 0; i < bs->n_components; i++) graph_free(bs->components[i]);
        free(bs->components);
    }
    if (bs->tds) {
        for (int i = 0; i < bs->n_components; i++) td_free(bs->tds[i]);
        free(bs->tds);
    }
    free(bs->component_id);
    free(bs);
}

int baker_solve_vc_components(BakerSubgraph* bs, int** solution) {
    if (!bs) return -1;
    int total = 0;
    for (int c = 0; c < bs->n_components; c++) {
        int* comp_sol = NULL;
        TreeDecomposition* nice_td = td_convert_to_nice(bs->tds[c]);
        int comp_cost = td_dp_vertex_cover(nice_td, &comp_sol);
        td_free(nice_td);
        if (comp_cost >= 0) total += comp_cost;
        if (comp_sol) free(comp_sol);
    }
    if (solution) *solution = NULL;
    return total;
}

int baker_solve_ds_components(BakerSubgraph* bs, int** solution) {
    if (!bs) return -1;
    int total = 0;
    for (int c = 0; c < bs->n_components; c++) {
        int* comp_sol = NULL;
        TreeDecomposition* nice_td = td_convert_to_nice(bs->tds[c]);
        int comp_cost = td_dp_dominating_set(nice_td, &comp_sol);
        td_free(nice_td);
        if (comp_cost >= 0) total += comp_cost;
        if (comp_sol) free(comp_sol);
    }
    if (solution) *solution = NULL;
    return total;
}

int baker_solve_is_components(BakerSubgraph* bs, int** solution) {
    if (!bs) return -1;
    int total = 0;
    for (int c = 0; c < bs->n_components; c++) {
        int* comp_sol = NULL;
        int comp_cost = td_dp_independent_set(bs->tds[c], &comp_sol);
        if (comp_cost >= 0) total += comp_cost;
        if (comp_sol) free(comp_sol);
    }
    if (solution) *solution = NULL;
    return total;
}

int baker_eptas_vertex_cover(const Graph* g, double epsilon, int** solution) {
    if (!g || epsilon <= 0.0) return -1;
    int ell = (int)ceil(1.0 / epsilon);
    if (ell < 1) ell = 1;
    int best = g->n + 1;

    for (int shift = 0; shift < ell; shift++) {
        BFSLayers* bl = baker_bfs_layers(g, 0);
        if (!bl) continue;
        BakerSubgraph* bs = baker_decompose(g, bl, ell, shift);
        baker_bfs_free(bl);
        if (!bs) continue;
        int cost = baker_solve_vc_components(bs, NULL);
        if (cost >= 0 && cost < best) best = cost;
        baker_subgraph_free(bs);
    }
    if (solution) *solution = NULL;
    return (best > g->n) ? -1 : best;
}

int baker_eptas_dominating_set(const Graph* g, double epsilon, int** solution) {
    if (!g || epsilon <= 0.0) return -1;
    int ell = (int)ceil(1.0 / epsilon);
    if (ell < 1) ell = 1;
    int best = g->n + 1;

    for (int shift = 0; shift < ell; shift++) {
        BFSLayers* bl = baker_bfs_layers(g, 0);
        if (!bl) continue;
        BakerSubgraph* bs = baker_decompose(g, bl, ell, shift);
        baker_bfs_free(bl);
        if (!bs) continue;
        int cost = baker_solve_ds_components(bs, NULL);
        if (cost >= 0 && cost < best) best = cost;
        baker_subgraph_free(bs);
    }
    if (solution) *solution = NULL;
    return (best > g->n) ? -1 : best;
}

int baker_eptas_independent_set(const Graph* g, double epsilon, int** solution) {
    if (!g || epsilon <= 0.0) return -1;
    int ell = (int)ceil(1.0 / epsilon);
    if (ell < 1) ell = 1;
    int best = 0;

    for (int shift = 0; shift < ell; shift++) {
        BFSLayers* bl = baker_bfs_layers(g, 0);
        if (!bl) continue;
        BakerSubgraph* bs = baker_decompose(g, bl, ell, shift);
        baker_bfs_free(bl);
        if (!bs) continue;
        int cost = baker_solve_is_components(bs, NULL);
        if (cost > best) best = cost;
        baker_subgraph_free(bs);
    }
    if (solution) *solution = NULL;
    return best;
}

double baker_approximation_ratio(double epsilon) {
    return 1.0 + epsilon;
}

double baker_time_bound(double epsilon, int n) {
    double ell = ceil(1.0 / epsilon);
    return pow(2.0, 3.0 * ell) * n * n;
}
