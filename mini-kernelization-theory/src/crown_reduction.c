#include "crown_reduction.h"
#include "kernelization.h"
#include "kernel_graph.h"
#include <string.h>
#include <stdlib.h>

CrownDecomposition* crown_create(void) {
    CrownDecomposition* cd = calloc(1, sizeof(CrownDecomposition));
    if (!cd) return NULL;
    cd->is_valid = false;
    return cd;
}

void crown_free(CrownDecomposition* cd) {
    if (!cd) return;
    free(cd->head); free(cd->crown); free(cd->rest);
    free(cd->matching_h_to_c); free(cd);
}

void crown_print(const CrownDecomposition* cd) {
    if (!cd) { printf("CrownDecomposition(NULL)\n"); return; }
    printf("CrownDecomposition %s:\n", cd->is_valid ? "(valid)" : "(invalid)");
    printf("  Head(H): %d, Crown(C): %d, Rest(R): %d\n",
           cd->head_size, cd->crown_size, cd->rest_size);
}

bool crown_validate(const CrownDecomposition* cd, const KernelGraph* g) {
    if (!cd || !g) return false;
    for (int ci = 0; ci < cd->crown_size; ci++) {
        int c = cd->crown[ci];
        for (int ri = 0; ri < cd->rest_size; ri++)
            if (g->adj[c][cd->rest[ri]]) return false;
    }
    for (int i = 0; i < cd->crown_size; i++)
        for (int j = i + 1; j < cd->crown_size; j++)
            if (g->adj[cd->crown[i]][cd->crown[j]]) return false;
    for (int hi = 0; hi < cd->head_size; hi++) {
        int h = cd->head[hi], c = cd->matching_h_to_c[hi];
        if (c < 0 || !g->adj[h][c]) return false;
        for (int hj = hi + 1; hj < cd->head_size; hj++)
            if (cd->matching_h_to_c[hj] == c) return false;
    }
    return true;
}

bool crown_find_greedy(const KernelGraph* g, CrownDecomposition** cd_out) {
    if (!g || !cd_out) return false;
    Matching* m = match_greedy(g);
    if (!m) return false;

    int n = g->n;
    bool* in_H = calloc(n, sizeof(bool));
    bool* vis = calloc(n, sizeof(bool));
    int* q = malloc(n * sizeof(int));
    int qh = 0, qt = 0;

    for (int v = 0; v < n; v++) {
        if (!g->active[v] || m->matched[v]) continue;
        in_H[v] = true; vis[v] = true; q[qt++] = v;
    }

    while (qh < qt) {
        int v = q[qh++];
        if (in_H[v]) {
            for (int j = 1; j <= g->adj_list[v][0]; j++) {
                int nb = g->adj_list[v][j];
                if (!g->active[nb] || vis[nb]) continue;
                if (m->match[v] != nb) { vis[nb] = true; q[qt++] = nb; }
            }
        } else {
            if (m->matched[v] && !vis[m->match[v]]) {
                in_H[m->match[v]] = true;
                vis[m->match[v]] = true;
                q[qt++] = m->match[v];
            }
        }
    }

    int hs = 0, cs = 0, rs = 0;
    for (int v = 0; v < n; v++) {
        if (!g->active[v]) continue;
        if (in_H[v]) hs++; else if (vis[v]) cs++; else rs++;
    }

    if (hs == 0 || cs == 0) {
        free(in_H); free(vis); free(q); match_free(m); return false;
    }

    CrownDecomposition* cd = crown_create();
    cd->head = malloc(hs * sizeof(int));
    cd->crown = malloc(cs * sizeof(int));
    cd->rest = malloc(rs * sizeof(int));
    cd->matching_h_to_c = malloc(hs * sizeof(int));
    int hi = 0, ci = 0, ri = 0;
    for (int v = 0; v < n; v++) {
        if (!g->active[v]) continue;
        if (in_H[v]) { cd->head[hi] = v; cd->matching_h_to_c[hi] = m->match[v]; hi++; }
        else if (vis[v]) cd->crown[ci++] = v;
        else cd->rest[ri++] = v;
    }
    cd->head_size = hs; cd->crown_size = cs; cd->rest_size = rs;
    cd->is_valid = true;
    *cd_out = cd;
    free(in_H); free(vis); free(q); match_free(m);
    return true;
}

bool crown_find_via_lp(const KernelGraph* g, CrownDecomposition** cd_out) {
    if (!g || !cd_out) return false;
    int n = g->n;
    BipartiteGraph* bg = bg_create(n, n);
    if (!bg) return false;
    for (int u = 0; u < n; u++) {
        if (!g->active[u]) continue;
        for (int v = u+1; v < n; v++) {
            if (!g->active[v]) continue;
            if (g->adj[u][v]) { bg_add_edge(bg,u,v); bg_add_edge(bg,v,u); }
        }
    }
    int* matchL = malloc(n * sizeof(int));
    int* matchR = malloc(n * sizeof(int));
    bg_max_matching(bg, matchL, matchR);

    bool* visL = calloc(n, sizeof(bool));
    bool* visR = calloc(n, sizeof(bool));
    int* q = malloc(2*n * sizeof(int));
    int qh = 0, qt = 0;
    for (int l = 0; l < n; l++)
        if (matchL[l] < 0) { visL[l] = true; q[qt++] = l; }

    while (qh < qt) {
        int v = q[qh++];
        if (v < n) {
            for (int r = 0; r < n; r++)
                if (bg->adj[v][r] && matchL[v] != r && !visR[r])
                    { visR[r] = true; q[qt++] = n + r; }
        } else {
            int r = v - n;
            if (matchR[r] >= 0 && !visL[matchR[r]])
                { visL[matchR[r]] = true; q[qt++] = matchR[r]; }
        }
    }

    int hs = 0, cs = 0, rs = 0;
    for (int v = 0; v < n; v++) {
        if (!g->active[v]) continue;
        if (visR[v]) hs++; else if (!visL[v]) cs++; else rs++;
    }

    if (hs == 0 && cs == 0) {
        free(matchL); free(matchR); free(visL); free(visR); free(q);
        bg_free(bg); return false;
    }

    CrownDecomposition* cd = crown_create();
    cd->head = malloc(hs * sizeof(int));
    cd->crown = malloc(cs * sizeof(int));
    cd->rest = malloc(rs * sizeof(int));
    cd->matching_h_to_c = malloc(hs * sizeof(int));
    int hi = 0, ci = 0, ri = 0;
    for (int v = 0; v < n; v++) {
        if (!g->active[v]) continue;
        if (visR[v]) {
            cd->head[hi] = v; cd->matching_h_to_c[hi] = -1;
            for (int j = 1; j <= g->adj_list[v][0]; j++) {
                int nb = g->adj_list[v][j];
                if (!visL[nb]) { cd->matching_h_to_c[hi] = nb; break; }
            }
            hi++;
        } else if (!visL[v]) cd->crown[ci++] = v;
        else cd->rest[ri++] = v;
    }
    cd->head_size = hs; cd->crown_size = cs; cd->rest_size = rs;
    cd->is_valid = true;

    *cd_out = cd;
    free(matchL); free(matchR); free(visL); free(visR); free(q);
    bg_free(bg);
    return true;
}

bool crown_find_via_matching(const KernelGraph* g, CrownDecomposition** cd_out) {
    if (!g || !cd_out) return false;
    return crown_find_via_lp(g, cd_out);
}

bool kernel_crown_exhaustive(const KernelGraph* g, int* k, KernelGraph** kernel) {
    if (!g || !k || !kernel) return false;
    KernelGraph* wg = kg_clone(g);
    if (!wg) return false;
    int wk = *k;
    int iterations = 0;
    while (iterations < 1000) {
        iterations++;
        CrownDecomposition* cd = NULL;
        if (!crown_find_via_lp(wg, &cd) || !cd || !cd->is_valid) {
            if (cd) crown_free(cd);
            break;
        }
        if (cd->head_size > wk) { crown_free(cd); kg_free(wg); return false; }
        for (int i = 0; i < cd->head_size; i++) kg_remove_vertex(wg, cd->head[i]);
        for (int i = 0; i < cd->crown_size; i++) kg_remove_vertex(wg, cd->crown[i]);
        wk -= cd->head_size;
        crown_free(cd);
        kg_compute_degrees(wg);
    }

    int nr = kg_count_active_vertices(wg);
    int* m = calloc(wg->n, sizeof(int));
    for (int i = 0; i < wg->n; i++) m[i] = -1;
    int idx = 0;
    for (int v = 0; v < wg->n; v++) if (wg->active[v]) m[v] = idx++;
    KernelGraph* ker = kg_create(nr);
    for (int u = 0; u < wg->n; u++) {
        if (m[u] < 0) continue;
        for (int v = u+1; v < wg->n; v++)
            if (m[v] >= 0 && wg->adj[u][v]) kg_add_edge(ker, m[u], m[v]);
    }
    kg_compute_degrees(ker);
    *kernel = ker; *k = wk;
    free(m); kg_free(wg);
    return true;
}

int crown_kernel_size_bound(int k) { return 3 * k; }

bool crown_has_no_crown_bound(const KernelGraph* g, int k, int* bound) {
    if (!g || !bound) return false;
    *bound = 3 * k;
    return kg_count_active_vertices(g) <= 3 * k;
}
