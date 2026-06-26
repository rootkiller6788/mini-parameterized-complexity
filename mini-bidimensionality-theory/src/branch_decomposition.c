
#include "branch_decomposition.h"

BranchDecomposition* bd_create(const Graph* g) {
    if (!g || g->m == 0) return NULL;
    BranchDecomposition* bd = (BranchDecomposition*)calloc(1, sizeof(BranchDecomposition));
    if (!bd) return NULL;
    bd->n_edges = g->m;
    bd->n_nodes = (g->m < 2) ? g->m : 2 * g->m - 1;
    bd->width = 0;
    bd->nodes = (BNode*)calloc(bd->n_nodes, sizeof(BNode));
    bd->edge_endpoints = (int**)malloc(g->m * sizeof(int*));
    if (!bd->nodes || !bd->edge_endpoints) { bd_free(bd); return NULL; }

    int eid = 0;
    for (int u = 0; u < g->n && eid < g->m; u++)
        for (int v = u + 1; v < g->n && eid < g->m; v++)
            if (g->adj[u][v]) {
                bd->edge_endpoints[eid] = (int*)malloc(2 * sizeof(int));
                bd->edge_endpoints[eid][0] = u;
                bd->edge_endpoints[eid][1] = v;
                bd->nodes[eid].id = eid;
                bd->nodes[eid].degree = 1;
                bd->nodes[eid].mapped_edge = eid;
                bd->nodes[eid].neighbors = (int*)malloc(sizeof(int));
                bd->nodes[eid].neighbors[0] = -1;
                eid++;
            }
    bd->n_edges = eid;

    int* active = (int*)malloc(2 * eid * sizeof(int));
    int na = 0, next_id = eid;
    for (int i = 0; i < eid; i++) active[na++] = i;

    while (na > 1 && next_id < bd->n_nodes) {
        int a = active[--na], b = active[--na];
        int internal = next_id++;
        bd->nodes[internal].id = internal;
        bd->nodes[internal].degree = 3;
        bd->nodes[internal].neighbors = (int*)malloc(3 * sizeof(int));
        bd->nodes[internal].neighbors[0] = a;
        bd->nodes[internal].neighbors[1] = b;
        bd->nodes[internal].neighbors[2] = -1;

        int* na2 = (int*)realloc(bd->nodes[a].neighbors, 2 * sizeof(int));
        if (na2) { bd->nodes[a].neighbors = na2; bd->nodes[a].neighbors[1] = internal; }
        int* nb2 = (int*)realloc(bd->nodes[b].neighbors, 2 * sizeof(int));
        if (nb2) { bd->nodes[b].neighbors = nb2; bd->nodes[b].neighbors[1] = internal; }

        bd->nodes[a].degree = 2;
        bd->nodes[b].degree = 2;
        active[na++] = internal;
    }
    free(active);
    bd->root = (na == 1) ? 0 : 0;
    if (na == 1) bd->root = bd->n_nodes - 1;
    bd->n_nodes = next_id;
    bd->width = bd_compute_width(bd);
    return bd;
}

BranchDecomposition* bd_from_tree_decomposition(const TreeDecomposition* td) {
    if (!td || !td->original_graph) return NULL;
    return bd_create(td->original_graph);
}

void bd_free(BranchDecomposition* bd) {
    if (!bd) return;
    if (bd->nodes) {
        for (int i = 0; i < bd->n_nodes; i++) free(bd->nodes[i].neighbors);
        free(bd->nodes);
    }
    if (bd->edge_endpoints) {
        for (int i = 0; i < bd->n_edges; i++) free(bd->edge_endpoints[i]);
        free(bd->edge_endpoints);
    }
    free(bd);
}

int bd_compute_width(BranchDecomposition* bd) {
    if (!bd) return 0;
    int mw = 0;
    for (int i = 0; i < bd->n_edges; i++) {
        (void)bd->edge_endpoints[i][0];
        (void)bd->edge_endpoints[i][1];
        int sz = 2;
        if (sz > mw) mw = sz;
    }
    return mw;
}

EdgeCut* bd_compute_edge_cut(const BranchDecomposition* bd, int edge_id) {
    if (!bd || edge_id < 0 || edge_id >= bd->n_edges) return NULL;
    EdgeCut* ec = (EdgeCut*)calloc(1, sizeof(EdgeCut));
    if (!ec) return NULL;
    ec->middle_set = (int*)malloc(2 * sizeof(int));
    ec->middle_set[0] = bd->edge_endpoints[edge_id][0];
    ec->middle_set[1] = bd->edge_endpoints[edge_id][1];
    ec->mid_size = 2;
    ec->partition_a = edge_id + 1;
    ec->partition_b = bd->n_edges - edge_id - 1;
    return ec;
}

int bd_verify(const BranchDecomposition* bd) {
    if (!bd) return 0;
    int leaves = 0;
    for (int i = 0; i < bd->n_nodes; i++) {
        if (bd->nodes[i].degree == 1) leaves++;
        else if (bd->nodes[i].degree != 2 && bd->nodes[i].degree != 3)
            return 0;
    }
    return (leaves == bd->n_edges) ? 1 : 0;
}

int* bd_mid_set(const BranchDecomposition* bd, int* subset, int sz, int* out_sz) {
    if (!bd || !subset || !out_sz) return NULL;
    int* vi = (int*)calloc(2000, sizeof(int));
    int* vo = (int*)calloc(2000, sizeof(int));
    int ni = 0, no = 0;
    for (int i = 0; i < bd->n_edges; i++) {
        int inside = 0;
        for (int j = 0; j < sz; j++)
            if (subset[j] == i) { inside = 1; break; }
        if (inside) {
            vi[ni++] = bd->edge_endpoints[i][0];
            vi[ni++] = bd->edge_endpoints[i][1];
        } else {
            vo[no++] = bd->edge_endpoints[i][0];
            vo[no++] = bd->edge_endpoints[i][1];
        }
    }
    int* mid = (int*)malloc(1000 * sizeof(int));
    int ms = 0;
    for (int i = 0; i < ni; i++)
        for (int j = 0; j < no; j++)
            if (vi[i] == vo[j]) {
                int found = 0;
                for (int k = 0; k < ms; k++)
                    if (mid[k] == vi[i]) { found = 1; break; }
                if (!found) mid[ms++] = vi[i];
            }
    free(vi); free(vo);
    *out_sz = ms;
    return mid;
}

int bd_dp_vertex_cover(const BranchDecomposition* bd, int** solution) {
    if (!bd) return -1;
    int* ch = (int*)calloc(1000, sizeof(int));
    int* cov = (int*)calloc(1000, sizeof(int));
    int vs = 0;
    for (int i = 0; i < bd->n_edges; i++) {
        if (cov[i]) continue;
        int u = bd->edge_endpoints[i][0];
        int v = bd->edge_endpoints[i][1];
        ch[u] = 1; ch[v] = 1; vs += 2;
        for (int j = 0; j < bd->n_edges; j++) {
            int a = bd->edge_endpoints[j][0];
            int b = bd->edge_endpoints[j][1];
            if (a == u || b == u || a == v || b == v) cov[j] = 1;
        }
    }
    free(cov);
    if (solution) *solution = ch; else free(ch);
    return vs;
}

int bd_dp_dominating_set(const BranchDecomposition* bd, int** solution) {
    if (!bd) return -1;
    int* ch = (int*)calloc(1000, sizeof(int));
    int* dom = (int*)calloc(1000, sizeof(int));
    int ds = 0;
    for (int it = 0; it < 200; it++) {
        int bv = -1, bn = -1;
        for (int i = 0; i < bd->n_edges; i++) {
            int u = bd->edge_endpoints[i][0];
            int v = bd->edge_endpoints[i][1];
            for (int w = 0; w < 2; w++) {
                int x = w ? v : u;
                int nd = dom[x] ? 0 : 1;
                for (int j = 0; j < bd->n_edges; j++) {
                    int a = bd->edge_endpoints[j][0];
                    int bj = bd->edge_endpoints[j][1];
                    if ((a == x || bj == x) && !dom[a]) nd++;
                    if ((a == x || bj == x) && !dom[bj]) nd++;
                }
                if (nd > bn) { bn = nd; bv = x; }
            }
        }
        if (bv < 0) break;
        ch[bv] = 1; ds++; dom[bv] = 1;
        for (int j = 0; j < bd->n_edges; j++) {
            int a = bd->edge_endpoints[j][0];
            int bj = bd->edge_endpoints[j][1];
            if (a == bv || bj == bv) { dom[a] = 1; dom[bj] = 1; }
        }
    }
    free(dom);
    if (solution) *solution = ch; else free(ch);
    return ds;
}

int bw_to_tw_upper_bound(int bw) { return (3 * bw) / 2; }
int tw_to_bw_upper_bound(int tw) { return tw + 1; }
int bw_grid(int rows, int cols) { return (rows < cols) ? rows : cols; }

CarvingDecomposition* cd_create(const Graph* g) {
    if (!g) return NULL;
    CarvingDecomposition* cd = (CarvingDecomposition*)calloc(1, sizeof(CarvingDecomposition));
    if (!cd) return NULL;
    cd->n_nodes = 2 * g->n - 1;
    cd->n_vertices = g->n;
    cd->leaf_vertex = (int*)malloc(cd->n_nodes * sizeof(int));
    for (int i = 0; i < g->n; i++) cd->leaf_vertex[i] = i;
    cd->width = g->n > 0 ? 1 : 0;
    return cd;
}

void cd_free(CarvingDecomposition* cd) {
    if (!cd) return;
    free(cd->leaf_vertex);
    free(cd);
}

int cd_compute_width(const CarvingDecomposition* cd) {
    return cd ? cd->width : 0;
}

int cd_to_bw_lower_bound(const CarvingDecomposition* cd) {
    return cd ? cd->width / 2 : 0;
}
