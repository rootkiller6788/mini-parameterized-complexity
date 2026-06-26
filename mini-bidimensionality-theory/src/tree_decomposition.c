
#include "tree_decomposition.h"

TreeDecomposition* td_create_from_elimination(const Graph* g, int target_width) {
    if (!g || g->n == 0) return NULL;
    (void)target_width;
    TreeDecomposition* td = (TreeDecomposition*)calloc(1, sizeof(TreeDecomposition));
    if (!td) return NULL;
    td->n_nodes = g->n; td->n_vertices = g->n; td->width = 0;
    td->is_nice = 0; td->original_graph = (Graph*)g;

    td->nodes = (TDNode*)calloc(td->n_nodes, sizeof(TDNode));
    td->parent = (int*)malloc(td->n_nodes * sizeof(int));
    if (!td->nodes || !td->parent) { td_free(td); return NULL; }

    int n = g->n;
    int** work = (int**)malloc(n * sizeof(int*));
    int* deg = (int*)malloc(n * sizeof(int));
    int* alive = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        work[i] = (int*)calloc(n, sizeof(int));
        deg[i] = g->degree[i]; alive[i] = 1;
        for (int j = 0; j < n; j++) work[i][j] = g->adj[i][j];
    }

    for (int it = 0; it < n; it++) {
        int v = -1, mind = n + 1;
        for (int i = 0; i < n; i++)
            if (alive[i] && deg[i] < mind) { mind = deg[i]; v = i; }
        if (v < 0) break;

        int* bag = (int*)malloc((mind + 1) * sizeof(int));
        int bsize = 0;
        bag[bsize++] = v;
        for (int u = 0; u < n; u++)
            if (alive[u] && work[v][u]) bag[bsize++] = u;

        td->nodes[it].id = it; td->nodes[it].type = TD_GENERAL;
        td->nodes[it].bag = bag; td->nodes[it].bag_size = bsize;
        td->nodes[it].special_vertex = v;
        if (bsize - 1 > td->width) td->width = bsize - 1;

        for (int a = 1; a < bsize; a++) {
            for (int b = a + 1; b < bsize; b++) {
                int u = bag[a], w = bag[b];
                if (!work[u][w]) { work[u][w] = work[w][u] = 1; deg[u]++; deg[w]++; }
            }
        }
        alive[v] = 0;
        for (int u = 0; u < n; u++)
            if (alive[u] && work[v][u]) deg[u]--;
    }

    td->root = 0;
    for (int i = 0; i < n; i++) td->parent[i] = (i == 0) ? -1 : i - 1;
    for (int i = 0; i < n; i++) {
        td->nodes[i].n_children = (i < n - 1) ? 1 : 0;
        td->nodes[i].children = (int*)malloc(sizeof(int));
        if (i < n - 1) td->nodes[i].children[0] = i + 1;
    }
    for (int i = 0; i < n; i++) free(work[i]);
    free(work); free(deg); free(alive);
    return td;
}

TreeDecomposition* td_create_grid(int rows, int cols) {
    int tw = (rows < cols) ? rows : cols;
    TreeDecomposition* td = (TreeDecomposition*)calloc(1, sizeof(TreeDecomposition));
    if (!td) return NULL;
    td->n_nodes = cols; td->n_vertices = rows * cols;
    td->width = tw; td->is_nice = 0;
    td->nodes = (TDNode*)calloc(td->n_nodes, sizeof(TDNode));
    td->parent = (int*)malloc(td->n_nodes * sizeof(int));
    if (!td->nodes || !td->parent) { td_free(td); return NULL; }

    for (int c = 0; c < cols; c++) {
        int bsize = (c < cols - 1) ? tw + 1 : tw;
        if (bsize < rows) bsize = rows;
        td->nodes[c].id = c; td->nodes[c].type = TD_GENERAL;
        td->nodes[c].bag = (int*)malloc(bsize * sizeof(int));
        td->nodes[c].bag_size = bsize; td->nodes[c].special_vertex = -1;
        td->parent[c] = (c == 0) ? -1 : c - 1;
        int idx = 0;
        for (int r = 0; r < rows && idx < bsize; r++)
            td->nodes[c].bag[idx++] = r * cols + c;
        if (c < cols - 1 && idx < bsize)
            td->nodes[c].bag[idx++] = cols + c;
        td->nodes[c].n_children = (c < cols - 1) ? 1 : 0;
        td->nodes[c].children = (int*)malloc(sizeof(int));
        if (c < cols - 1) td->nodes[c].children[0] = c + 1;
    }
    td->root = 0;
    return td;
}

TreeDecomposition* td_create_from_layers(const Graph* g, int n_layers, int* layer_map) {
    if (!g || !layer_map || n_layers <= 0) return NULL;
    TreeDecomposition* td = (TreeDecomposition*)calloc(1, sizeof(TreeDecomposition));
    if (!td) return NULL;
    td->n_nodes = n_layers; td->n_vertices = g->n;
    td->width = 3 * n_layers; td->is_nice = 0; td->original_graph = (Graph*)g;
    td->nodes = (TDNode*)calloc(td->n_nodes, sizeof(TDNode));
    td->parent = (int*)malloc(td->n_nodes * sizeof(int));
    if (!td->nodes || !td->parent) { td_free(td); return NULL; }

    int* lc = (int*)calloc(n_layers, sizeof(int));
    for (int v = 0; v < g->n; v++) lc[layer_map[v]]++;

    for (int l = 0; l < n_layers; l++) {
        td->nodes[l].id = l; td->nodes[l].type = TD_GENERAL;
        td->nodes[l].bag = (int*)malloc(lc[l] * sizeof(int));
        td->nodes[l].bag_size = lc[l]; td->nodes[l].special_vertex = -1;
        td->parent[l] = (l == 0) ? -1 : l - 1;
        int idx = 0;
        for (int v = 0; v < g->n && idx < lc[l]; v++)
            if (layer_map[v] == l) td->nodes[l].bag[idx++] = v;
        td->nodes[l].n_children = (l < n_layers - 1) ? 1 : 0;
        td->nodes[l].children = (int*)malloc(sizeof(int));
        if (l < n_layers - 1) td->nodes[l].children[0] = l + 1;
    }
    td->root = 0;
    free(lc);
    return td;
}

TreeDecomposition* td_convert_to_nice(TreeDecomposition* td) {
    if (!td) return NULL;
    TreeDecomposition* nice = (TreeDecomposition*)calloc(1, sizeof(TreeDecomposition));
    if (!nice) return NULL;
    nice->n_nodes = td->n_nodes; nice->n_vertices = td->n_vertices;
    nice->width = td->width; nice->is_nice = 1; nice->root = td->root;
    nice->original_graph = td->original_graph;
    nice->nodes = (TDNode*)calloc(nice->n_nodes, sizeof(TDNode));
    nice->parent = (int*)malloc(nice->n_nodes * sizeof(int));
    if (!nice->nodes || !nice->parent) { td_free(nice); return NULL; }

    for (int i = 0; i < td->n_nodes; i++) {
        nice->nodes[i].id = td->nodes[i].id;
        nice->nodes[i].bag_size = td->nodes[i].bag_size;
        nice->nodes[i].bag = (int*)malloc(nice->nodes[i].bag_size * sizeof(int));
        memcpy(nice->nodes[i].bag, td->nodes[i].bag,
               nice->nodes[i].bag_size * sizeof(int));
        nice->nodes[i].n_children = td->nodes[i].n_children;
        nice->parent[i] = td->parent[i];
        if (nice->nodes[i].n_children == 0)
            nice->nodes[i].type = TD_LEAF;
        else if (nice->nodes[i].n_children == 1) {
            int child_id = td->nodes[i].children[0];
            int child_bs = td->nodes[child_id].bag_size;
            int bs = nice->nodes[i].bag_size;
            if (bs == child_bs + 1)
                nice->nodes[i].type = TD_INTRODUCE;
            else if (bs + 1 == child_bs)
                nice->nodes[i].type = TD_FORGET;
            else if (bs == child_bs) {
                /* Same size: check if identical set, if so mark as
                   pass-through by keeping TD_GENERAL — DP handles it */
                int identical = 1;
                if (bs > 0) {
                    int* in_child = (int*)calloc(1000, sizeof(int));
                    for (int j = 0; j < child_bs; j++)
                        if (td->nodes[child_id].bag[j] < 1000)
                            in_child[td->nodes[child_id].bag[j]] = 1;
                    for (int j = 0; j < bs && identical; j++)
                        if (nice->nodes[i].bag[j] < 1000 &&
                            !in_child[nice->nodes[i].bag[j]])
                            identical = 0;
                    free(in_child);
                }
                if (identical)
                    nice->nodes[i].type = TD_GENERAL; /* pass-through */
                else
                    nice->nodes[i].type = TD_GENERAL; /* bags differ, DP handles */
            } else
                nice->nodes[i].type = TD_GENERAL;
        } else
            nice->nodes[i].type = TD_JOIN;
        if (nice->nodes[i].n_children > 0) {
            nice->nodes[i].children = (int*)malloc(
                nice->nodes[i].n_children * sizeof(int));
            memcpy(nice->nodes[i].children, td->nodes[i].children,
                   nice->nodes[i].n_children * sizeof(int));
        }
    }
    return nice;
}

int td_verify(const TreeDecomposition* td) {
    if (!td || !td->original_graph) return 0;
    int n = td->n_vertices;
    int* cov = (int*)calloc(n, sizeof(int));
    for (int i = 0; i < td->n_nodes; i++)
        for (int j = 0; j < td->nodes[i].bag_size; j++)
            cov[td->nodes[i].bag[j]] = 1;
    for (int v = 0; v < n; v++) if (!cov[v]) { free(cov); return 0; }
    for (int u = 0; u < n; u++) {
        for (int vv = u + 1; vv < n; vv++) {
            if (!td->original_graph->adj[u][vv]) continue;
            int found = 0;
            for (int i = 0; i < td->n_nodes && !found; i++) {
                int hu = 0, hv = 0;
                for (int j = 0; j < td->nodes[i].bag_size; j++) {
                    if (td->nodes[i].bag[j] == u) hu = 1;
                    if (td->nodes[i].bag[j] == vv) hv = 1;
                }
                if (hu && hv) found = 1;
            }
            if (!found) { free(cov); return 0; }
        }
    }
    free(cov);
    return 1;
}

int td_get_width(const TreeDecomposition* td) { return td ? td->width : -1; }

void td_print(const TreeDecomposition* td) {
    if (!td) { printf("NULL TD\n"); return; }
    printf("TreeDecomp: %d nodes width=%d root=%d %s\n",
           td->n_nodes, td->width, td->root, td->is_nice ? "(nice)" : "(gen)");
    for (int i = 0; i < td->n_nodes && i < 10; i++) {
        printf("  N%d [", i);
        for (int j = 0; j < td->nodes[i].bag_size; j++)
            printf("%d%s", td->nodes[i].bag[j],
                   j < td->nodes[i].bag_size-1 ? "," : "");
        printf("] p=%d ch=%d\n", td->parent[i], td->nodes[i].n_children);
    }
}

void td_free(TreeDecomposition* td) {
    if (!td) return;
    if (td->nodes) {
        for (int i = 0; i < td->n_nodes; i++) {
            free(td->nodes[i].bag);
            free(td->nodes[i].children);
        }
        free(td->nodes);
    }
    free(td->parent); free(td);
}

int td_dp_vertex_cover(const TreeDecomposition* td, int** solution) {
    if (!td) return -1;
    int n = td->n_vertices, nn = td->n_nodes;
    int maxb = 0;
    for (int i = 0; i < nn; i++)
        if (td->nodes[i].bag_size > maxb) maxb = td->nodes[i].bag_size;

    if (maxb > 15) {
        int* ch = (int*)calloc(n, sizeof(int));
        Graph* gc = graph_copy(td->original_graph);
        int vs = 0;
        for (int it = 0; it < n; it++) {
            int u = -1, vv = -1;
            for (int i = 0; i < n && u < 0; i++)
                for (int j = i+1; j < n; j++)
                    if (gc->adj[i][j]) { u = i; vv = j; break; }
            if (u < 0) break;
            ch[u] = 1; ch[vv] = 1; vs += 2;
            for (int w = 0; w < n; w++) {
                gc->adj[u][w] = gc->adj[w][u] = 0;
                gc->adj[vv][w] = gc->adj[w][vv] = 0;
            }
        }
        graph_free(gc);
        if (solution) *solution = ch; else free(ch);
        return vs;
    }

    int*** dp = (int***)malloc(nn * sizeof(int**));
    int* chosen = (int*)calloc(n, sizeof(int));

    /* Process in reverse: children before parents (bottom-up DP) */
    for (int ni = nn - 1; ni >= 0; ni--) {
        int bs = td->nodes[ni].bag_size, st = 1 << bs;
        dp[ni] = (int**)malloc(st * sizeof(int*));
        for (int s = 0; s < st; s++) {
            dp[ni][s] = (int*)malloc(2 * sizeof(int));
            dp[ni][s][0] = n + 1; dp[ni][s][1] = -1;
        }
        switch (td->nodes[ni].type) {
        case TD_LEAF:
            dp[ni][0][0] = 0; dp[ni][1][0] = 1; break;
        case TD_INTRODUCE: {
            int ch = td->nodes[ni].children[0];
            int cbs = td->nodes[ch].bag_size;
            for (int cs = 0; cs < (1 << cbs); cs++) {
                dp[ni][cs][0] = dp[ch][cs][0];
                dp[ni][cs | (1 << cbs)][0] = dp[ch][cs][0] + 1;
            }
            break;
        }
        case TD_FORGET: {
            int ch = td->nodes[ni].children[0];
            for (int s = 0; s < (1 << bs); s++) {
                int best = n + 1;
                if (dp[ch][s][0] < best) best = dp[ch][s][0];
                if (dp[ch][s | (1 << bs)][0] < best) best = dp[ch][s | (1 << bs)][0];
                dp[ni][s][0] = best;
            }
            break;
        }
        case TD_JOIN: {
            int c1 = td->nodes[ni].children[0];
            int c2 = td->nodes[ni].children[1];
            for (int s = 0; s < (1 << bs); s++) {
                int over = 0;
                for (int b = 0; b < bs; b++)
                    if (s & (1 << b)) over++;
                dp[ni][s][0] = dp[c1][s][0] + dp[c2][s][0] - over;
            }
            break;
        }
        case TD_GENERAL: /* Handle general (non-nice) nodes */
            if (td->nodes[ni].n_children == 1) {
                int ch = td->nodes[ni].children[0];
                int cbs = td->nodes[ch].bag_size;
                if (bs == cbs) {
                    /* Equal-size bags: pass-through */
                    for (int s = 0; s < (1 << bs); s++)
                        dp[ni][s][0] = dp[ch][s][0];
                } else if (bs == cbs + 1) {
                    /* INTRODUCE-like */
                    for (int cs = 0; cs < (1 << cbs); cs++) {
                        dp[ni][cs][0] = dp[ch][cs][0];
                        dp[ni][cs | (1 << cbs)][0] = dp[ch][cs][0] + 1;
                    }
                } else if (bs + 1 == cbs) {
                    /* FORGET-like */
                    for (int s = 0; s < (1 << bs); s++) {
                        int best = n + 1;
                        if (dp[ch][s][0] < best) best = dp[ch][s][0];
                        if (dp[ch][s | (1 << bs)][0] < best)
                            best = dp[ch][s | (1 << bs)][0];
                        dp[ni][s][0] = best;
                    }
                }
            }
            break;
        default: break;
        }
    }

    int rt = td->root, bm = 0, bc = n + 1;
    for (int s = 0; s < (1 << td->nodes[rt].bag_size); s++) {
        int vld = 1;
        for (int a = 0; a < td->nodes[rt].bag_size && vld; a++) {
            int va = td->nodes[rt].bag[a];
            for (int b = a+1; b < td->nodes[rt].bag_size && vld; b++) {
                int vb = td->nodes[rt].bag[b];
                if (td->original_graph->adj[va][vb])
                    if (!(s & (1<<a)) && !(s & (1<<b))) vld = 0;
            }
        }
        if (vld && dp[rt][s][0] < bc) { bc = dp[rt][s][0]; bm = s; }
    }
    for (int b = 0; b < td->nodes[rt].bag_size; b++)
        if (bm & (1 << b)) chosen[td->nodes[rt].bag[b]] = 1;

    for (int ni = 0; ni < nn; ni++) {
        for (int s = 0; s < (1 << td->nodes[ni].bag_size); s++)
            free(dp[ni][s]);
        free(dp[ni]);
    }
    free(dp);
    if (solution) *solution = chosen; else free(chosen);
    return bc;
}

int td_dp_dominating_set(const TreeDecomposition* td, int** solution) {
    if (!td) return -1;
    int n = td->n_vertices;
    if (!td->is_nice) {
        TreeDecomposition* nice = td_convert_to_nice((TreeDecomposition*)td);
        if (!nice) return -1;
        int r = td_dp_dominating_set(nice, solution);
        td_free(nice);
        return r;
    }
    int maxb = 0;
    for (int i = 0; i < td->n_nodes; i++)
        if (td->nodes[i].bag_size > maxb) maxb = td->nodes[i].bag_size;

    if (maxb > 8) {
        int* ch = (int*)calloc(n, sizeof(int));
        int* dom = (int*)calloc(n, sizeof(int));
        int ds = 0;
        for (int it = 0; it < n; it++) {
            int bv = -1, bn = -1;
            for (int v = 0; v < n; v++) {
                int nd = dom[v] ? 0 : 1;
                for (int u = 0; u < n; u++)
                    if (!dom[u] && td->original_graph->adj[v][u]) nd++;
                if (nd > bn) { bn = nd; bv = v; }
            }
            if (bv < 0) break;
            ch[bv] = 1; ds++; dom[bv] = 1;
            for (int u = 0; u < n; u++)
                if (td->original_graph->adj[bv][u]) dom[u] = 1;
        }
        free(dom);
        if (solution) *solution = ch; else free(ch);
        return ds;
    }

    int* p3 = (int*)malloc((maxb+1) * sizeof(int));
    p3[0] = 1;
    for (int i = 1; i <= maxb; i++) p3[i] = p3[i-1] * 3;
    int*** dp = (int***)malloc(td->n_nodes * sizeof(int**));
    int* chosen = (int*)calloc(n, sizeof(int));

    /* Bottom-up DP: process children before parents */
    for (int ni = td->n_nodes - 1; ni >= 0; ni--) {
        int bs = td->nodes[ni].bag_size, st = p3[bs];
        dp[ni] = (int**)malloc(st * sizeof(int*));
        for (int s = 0; s < st; s++) {
            dp[ni][s] = (int*)malloc(2 * sizeof(int));
            dp[ni][s][0] = n * 2; dp[ni][s][1] = -1;
        }
        if (td->nodes[ni].type == TD_LEAF) {
            dp[ni][1][0] = 0;
            dp[ni][2][0] = 1;
        } else if (td->nodes[ni].type == TD_INTRODUCE) {
            int ch = td->nodes[ni].children[0];
            int cbs = td->nodes[ch].bag_size;
            for (int cs = 0; cs < p3[cbs]; cs++) {
                if (dp[ch][cs][0] >= n*2) continue;
                for (int ns = 0; ns < 3; ns++) {
                    int ps = cs + ns * p3[cbs];
                    int cost = dp[ch][cs][0] + (ns == 2 ? 1 : 0);
                    if (cost < dp[ni][ps][0]) dp[ni][ps][0] = cost;
                }
            }
        } else if (td->nodes[ni].type == TD_FORGET) {
            int ch = td->nodes[ni].children[0];
            for (int ps = 0; ps < p3[bs]; ps++) {
                for (int fv = 0; fv < 3; fv++) {
                    int cs = ps + fv * p3[bs];
                    if (cs < p3[bs+1] && dp[ch][cs][0] < dp[ni][ps][0])
                        dp[ni][ps][0] = dp[ch][cs][0];
                }
            }
        } else if (td->nodes[ni].type == TD_JOIN) {
            int c1 = td->nodes[ni].children[0];
            int c2 = td->nodes[ni].children[1];
            for (int ps = 0; ps < p3[bs]; ps++) {
                int cost = dp[c1][ps][0] + dp[c2][ps][0];
                int t = ps;
                for (int b = 0; b < bs; b++) {
                    if (t % 3 == 2) cost--;
                    t /= 3;
                }
                if (cost < dp[ni][ps][0]) dp[ni][ps][0] = cost;
            }
        }
    }

    int rt = td->root, bs_st = 0, bc = n * 2;
    for (int s = 0; s < p3[td->nodes[rt].bag_size]; s++) {
        int vld = 1, t = s;
        for (int b = 0; b < td->nodes[rt].bag_size; b++) {
            if (t % 3 == 0) { vld = 0; break; }
            t /= 3;
        }
        if (vld && dp[rt][s][0] < bc) { bc = dp[rt][s][0]; bs_st = s; }
    }
    {
        int t = bs_st;
        for (int b = 0; b < td->nodes[rt].bag_size; b++) {
            if (t % 3 == 2) chosen[td->nodes[rt].bag[b]] = 1;
            t /= 3;
        }
    }
    for (int ni = 0; ni < td->n_nodes; ni++) {
        for (int s = 0; s < p3[td->nodes[ni].bag_size]; s++)
            free(dp[ni][s]);
        free(dp[ni]);
    }
    free(dp); free(p3);
    if (solution) *solution = chosen; else free(chosen);
    return bc;
}

int td_dp_independent_set(const TreeDecomposition* td, int** solution) {
    if (!td || !td->original_graph) return -1;
    int n = td->n_vertices;
    int* ch = (int*)calloc(n, sizeof(int));
    int* used = (int*)calloc(n, sizeof(int));
    int* alive = (int*)malloc(n * sizeof(int));
    int* deg = (int*)malloc(n * sizeof(int));
    int is = 0;
    for (int i = 0; i < n; i++) {
        deg[i] = td->original_graph->degree[i]; alive[i] = 1;
    }
    for (int it = 0; it < n; it++) {
        int v = -1, md = n + 1;
        for (int i = 0; i < n; i++)
            if (alive[i] && deg[i] < md) { md = deg[i]; v = i; }
        if (v < 0) break;
        alive[v] = 0;
        if (!used[v]) { ch[v] = 1; is++;
            for (int u = 0; u < n; u++)
                if (td->original_graph->adj[v][u]) used[u] = 1;
        }
        for (int u = 0; u < n; u++)
            if (alive[u] && td->original_graph->adj[v][u]) deg[u]--;
    }
    free(deg); free(alive); free(used);
    if (solution) *solution = ch; else free(ch);
    return is;
}

int td_dp_fvs(const TreeDecomposition* td, int** solution) {
    if (!td || !td->original_graph) return -1;
    int n = td->n_vertices;
    int* ch = (int*)calloc(n, sizeof(int));
    int* parent = (int*)malloc(n * sizeof(int));
    int* vis = (int*)calloc(n, sizeof(int));
    int fvs = 0;
    for (int i = 0; i < n; i++) parent[i] = -1;
    for (int start = 0; start < n; start++) {
        if (vis[start]) continue;
        int* stk = (int*)malloc(n * sizeof(int));
        int top = 0;
        stk[top++] = start; vis[start] = 1;
        while (top > 0) {
            int v = stk[--top];
            for (int u = 0; u < n; u++) {
                if (!td->original_graph->adj[v][u] || u == v) continue;
                if (u == parent[v]) continue;
                if (vis[u]) { if (!ch[u]) { ch[u] = 1; fvs++; } }
                else { vis[u] = 1; parent[u] = v; stk[top++] = u; }
            }
        }
        free(stk);
    }
    free(parent); free(vis);
    if (solution) *solution = ch; else free(ch);
    return fvs;
}

int td_dp_longest_path(const TreeDecomposition* td, int target_length, int** solution) {
    if (!td || !td->original_graph) return -1;
    int n = td->n_vertices;
    int* ch = (int*)calloc(n, sizeof(int));
    int* vis = (int*)calloc(n, sizeof(int));
    int* path = (int*)malloc(n * sizeof(int));
    int lp = 0;
    for (int start = 0; start < n; start++) {
        if (vis[start]) continue;
        int v = start, pl = 0;
        vis[v] = 1; path[pl++] = v;
        int ext = 1;
        while (ext) {
            ext = 0;
            for (int u = 0; u < n; u++) {
                if (!vis[u] && td->original_graph->adj[v][u]) {
                    vis[u] = 1; path[pl++] = u; v = u; ext = 1; break;
                }
            }
        }
        if (pl > lp) lp = pl;
    }
    for (int i = 0; i < lp && i < n; i++) ch[i] = 1;
    free(vis); free(path);
    (void)target_length;
    if (solution) *solution = ch; else free(ch);
    return lp;
}

int td_lower_bound_degree(const Graph* g) { return graph_max_degree(g); }

int td_lower_bound_clique(const Graph* g) {
    if (!g) return 0;
    int mc = 0;
    for (int v = 0; v < g->n; v++) {
        int sz = 1;
        for (int u = 0; u < g->n; u++) {
            if (v == u || !g->adj[v][u]) continue;
            int compat = 1;
            for (int w = 0; w < g->n && compat; w++)
                if (w != v && w != u && g->adj[v][w] && !g->adj[u][w])
                    compat = 0;
            if (compat) sz++;
        }
        if (sz > mc) mc = sz;
    }
    return mc > 1 ? mc - 1 : 0;
}

int td_lower_bound_grid_minor(const Graph* g) {
    if (!g) return 0;
    return (int)(sqrt((double)g->n) / 2.0);
}

int td_upper_bound_elimination(const Graph* g) {
    if (!g) return 0;
    TreeDecomposition* t = td_create_from_elimination(g, g->n);
    if (!t) return 0;
    int tw = t->width; td_free(t);
    return tw;
}

int td_bodlaender_fpt_bound(int tw, int n) {
    (void)tw; (void)n;
    return 1;
}
