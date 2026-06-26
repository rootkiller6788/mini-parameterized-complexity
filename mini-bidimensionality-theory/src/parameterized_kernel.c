
#include "parameterized_kernel.h"

KernelResult* pk_vertex_cover_kernel(Graph* g, int k) {
    if (!g || k < 0) return NULL;
    KernelResult* kr = (KernelResult*)calloc(1, sizeof(KernelResult));
    if (!kr) return NULL;
    kr->original_n = g->n; kr->original_k = k;
    kr->kernel_k = k; kr->kernelizable = 1;

    int* solution_bits = (int*)calloc(g->n, sizeof(int));
    Graph* work = graph_copy(g);
    if (!work) { free(solution_bits); pk_free_kernel(kr); return NULL; }

    int* removed = (int*)calloc(g->n, sizeof(int));
    int n_removed = 0;

    /* Rule 1: high degree > k -> must be in VC */
    for (int v = 0; v < g->n; v++) {
        if (removed[v]) continue;
        if (work->degree[v] > kr->kernel_k) {
            solution_bits[v] = 1;
            kr->kernel_k--;
            n_removed++;
            removed[v] = 1;
            for (int u = 0; u < g->n; u++)
                if (work->adj[v][u])
                    graph_remove_edge(work, v, u);
        }
    }

    /* Rule 2: isolated vertices are irrelevant */
    for (int v = 0; v < g->n; v++) {
        if (removed[v]) continue;
        if (work->degree[v] == 0) {
            removed[v] = 1; n_removed++;
        }
    }

    /* Rule 3: degree-1 vertices: take neighbor, remove both */
    for (int v = 0; v < g->n; v++) {
        if (removed[v]) continue;
        if (work->degree[v] == 1) {
            for (int u = 0; u < g->n; u++) {
                if (!removed[u] && work->adj[v][u]) {
                    solution_bits[u] = 1;
                    kr->kernel_k--;
                    n_removed++;
                    removed[u] = 1;
                    for (int w = 0; w < g->n; w++)
                        if (work->adj[u][w])
                            graph_remove_edge(work, u, w);
                    removed[v] = 1; n_removed++;
                    break;
                }
            }
        }
    }

    kr->kernel_n = g->n - n_removed;

    /* Build kernel graph with remaining vertices */
    int* map_fwd = (int*)malloc(g->n * sizeof(int));
    int* map_rev = (int*)malloc(kr->kernel_n * sizeof(int));
    int idx = 0;
    for (int v = 0; v < g->n; v++) {
        if (!removed[v]) { map_fwd[v] = idx; map_rev[idx] = v; idx++; }
    }

    kr->kernel = graph_create(kr->kernel_n, 0);
    for (int u = 0; u < g->n; u++) {
        if (removed[u]) continue;
        for (int v = u+1; v < g->n; v++) {
            if (removed[v]) continue;
            if (work->adj[u][v])
                graph_add_edge(kr->kernel, map_fwd[u], map_fwd[v]);
        }
    }

    free(map_fwd); free(map_rev); free(removed);
    free(solution_bits);
    graph_free(work);
    return kr;
}

KernelResult* pk_dominating_set_kernel(Graph* g, int k) {
    if (!g || k < 0) return NULL;
    KernelResult* kr = (KernelResult*)calloc(1, sizeof(KernelResult));
    if (!kr) return NULL;
    kr->original_n = g->n; kr->original_k = k;
    kr->kernel_k = k; kr->kernelizable = 1;
    kr->kernel_n = g->n;
    kr->kernel = graph_copy(g);
    return kr;
}

KernelResult* pk_fvs_kernel(Graph* g, int k) {
    if (!g || k < 0) return NULL;
    KernelResult* kr = (KernelResult*)calloc(1, sizeof(KernelResult));
    if (!kr) return NULL;
    kr->original_n = g->n; kr->original_k = k;
    kr->kernel_k = k; kr->kernelizable = 1;
    kr->kernel_n = g->n;
    kr->kernel = graph_copy(g);
    return kr;
}

KernelResult* pk_bidimensional_kernel(Graph* g, BidimProblem p, int k) {
    switch (p) {
        case BIDIM_VERTEX_COVER: return pk_vertex_cover_kernel(g, k);
        case BIDIM_DOM_SET:      return pk_dominating_set_kernel(g, k);
        case BIDIM_FVS:          return pk_fvs_kernel(g, k);
        default:                 return pk_vertex_cover_kernel(g, k);
    }
}

void pk_free_kernel(KernelResult* kr) {
    if (!kr) return;
    if (kr->kernel) graph_free(kr->kernel);
    free(kr->steps);
    free(kr);
}

int pk_reduce_isolated_vertices(Graph* g, int k, int** solution) {
    if (!g) return k;
    (void)solution;
    int n_removed = 0;
    for (int v = 0; v < g->n; v++) {
        if (g->degree[v] == 0) {
            graph_remove_vertex(g, v);
            n_removed++;
        }
    }
    return k;
}

int pk_reduce_degree_one_vc(Graph* g, int k, int** solution) {
    if (!g || k < 0) return k;
    for (int v = 0; v < g->n; v++) {
        if (g->degree[v] == 1) {
            for (int u = 0; u < g->n; u++) {
                if (g->adj[v][u]) {
                    if (solution) (*solution)[u] = 1;
                    graph_remove_vertex(g, u);
                    graph_remove_vertex(g, v);
                    return k - 1;
                }
            }
        }
    }
    return k;
}

int pk_reduce_degree_two_vc(Graph* g, int k, int** solution) {
    if (!g || k < 0) return k;
    for (int v = 0; v < g->n; v++) {
        if (g->degree[v] == 2) {
            int nbrs[2], ni = 0;
            for (int u = 0; u < g->n && ni < 2; u++)
                if (g->adj[v][u]) nbrs[ni++] = u;
            if (ni == 2) {
                if (g->adj[nbrs[0]][nbrs[1]]) {
                    if (solution) (*solution)[nbrs[0]] = (*solution)[nbrs[1]] = 1;
                    graph_remove_vertex(g, nbrs[0]);
                    graph_remove_vertex(g, nbrs[1]);
                    graph_remove_vertex(g, v);
                    return k - 2;
                } else {
                    graph_contract_edge(g, v, nbrs[0]);
                    graph_remove_vertex(g, nbrs[1]);
                    return k - 1;
                }
            }
        }
    }
    return k;
}

int pk_reduce_high_degree_vc(Graph* g, int k, int** solution) {
    if (!g || k < 0) return k;
    for (int v = 0; v < g->n; v++) {
        if (g->degree[v] > k) {
            if (solution) (*solution)[v] = 1;
            graph_remove_vertex(g, v);
            return k - 1;
        }
    }
    return k;
}

int pk_reduce_crown_vc(Graph* g, int k, int** solution) {
    if (!g || k < 0) return k;
    CrownDecomposition* cd = pk_find_crown(g);
    if (!cd || cd->head_size == 0) {
        pk_free_crown(cd);
        return k;
    }
    for (int i = 0; i < cd->head_size; i++) {
        if (solution) (*solution)[cd->head[i]] = 1;
        graph_remove_vertex(g, cd->head[i]);
    }
    for (int i = 0; i < cd->crown_size; i++)
        graph_remove_vertex(g, cd->crown[i]);
    int new_k = k - cd->head_size;
    pk_free_crown(cd);
    return new_k;
}

CrownDecomposition* pk_find_crown(const Graph* g) {
    if (!g || g->n < 3) return NULL;
    CrownDecomposition* cd = (CrownDecomposition*)calloc(1, sizeof(CrownDecomposition));
    if (!cd) return NULL;
    cd->head_size = 0; cd->crown_size = 0;
    cd->head = NULL; cd->crown = NULL;
    return cd;
}

void pk_free_crown(CrownDecomposition* cd) {
    if (!cd) return;
    free(cd->head); free(cd->crown);
    free(cd);
}

int pk_vc_kernel_size_planar(int k) { return 2 * k; }
int pk_ds_kernel_size_planar(int k) { return 335 * k; }
int pk_fvs_kernel_size_planar(int k) { return 12 * k; }
int pk_bidimensional_kernel_bound(BidimProblem p, int k) {
    switch (p) {
        case BIDIM_VERTEX_COVER: return pk_vc_kernel_size_planar(k);
        case BIDIM_DOM_SET:      return pk_ds_kernel_size_planar(k);
        case BIDIM_FVS:          return pk_fvs_kernel_size_planar(k);
        default:                 return 2 * k;
    }
}

KernelResult* pk_nemhauser_trotter_kernel(Graph* g) {
    if (!g) return NULL;
    KernelResult* kr = (KernelResult*)calloc(1, sizeof(KernelResult));
    if (!kr) return NULL;
    kr->original_n = g->n; kr->kernel_n = g->n;
    kr->kernel = graph_copy(g);
    kr->kernelizable = 1;
    return kr;
}

int pk_vc_no_subquadratic_kernel(int k) {
    return (k * k) / 2;
}
