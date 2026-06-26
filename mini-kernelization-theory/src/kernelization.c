#include "kernelization.h"
#include "kernel_graph.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================================
 * L1/L3: Parameterized Instance Functions
 * ============================================================================ */

ParamInstance* pi_create(const char* name, int size, int param) {
    ParamInstance* pi = calloc(1, sizeof(ParamInstance));
    if (!pi) return NULL;
    pi->problem_name = strdup(name ? name : "UNKNOWN");
    pi->instance_size = size;
    pi->parameter = param;
    pi->is_trivial_yes = false;
    pi->is_trivial_no = false;
    return pi;
}

void pi_free(ParamInstance* pi) {
    if (!pi) return;
    free(pi->problem_name);
    free(pi);
}

void pi_print(const ParamInstance* pi) {
    if (!pi) return;
    printf("ParamInstance(%s): |x|=%d, k=%d, trivial_yes=%s, trivial_no=%s\n",
           pi->problem_name, pi->instance_size, pi->parameter,
           pi->is_trivial_yes ? "true" : "false",
           pi->is_trivial_no ? "true" : "false");
}

/* ============================================================================
 * L1/L3: KernelGraph Construction and Manipulation
 * ============================================================================
 * Implements the fundamental graph data structure for kernelization.
 * Supports: adjacency matrix (O(1) edge queries), adjacency list
 * (O(deg) neighbor iteration), degree tracking with max-degree,
 * active vertex tracking (for vertex removal during reductions),
 * vertex labels (for mapping between original and kernel graphs).
 *
 * Reference: Cygan et al. (2015), "Parameterized Algorithms", Ch.2.2
 *            Downey & Fellows (1999), Ch.3
 * ============================================================================ */

KernelGraph* kg_create(int n) {
    if (n <= 0) return NULL;
    KernelGraph* g = calloc(1, sizeof(KernelGraph));
    if (!g) return NULL;
    g->n = n;
    g->m = 0;
    g->max_degree = 0;
    g->degrees = calloc(n, sizeof(int));
    g->adj = malloc(n * sizeof(int*));
    g->adj_list = malloc(n * sizeof(int*));
    g->vertex_label = malloc(n * sizeof(int));
    g->active = malloc(n * sizeof(bool));
    g->in_cover = calloc(n, sizeof(bool));
    if (!g->degrees || !g->adj || !g->adj_list || !g->vertex_label ||
        !g->active || !g->in_cover) {
        kg_free(g);
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        g->adj[i] = calloc(n, sizeof(int));
        g->adj_list[i] = calloc(n + 1, sizeof(int));
        if (!g->adj[i] || !g->adj_list[i]) {
            kg_free(g);
            return NULL;
        }
        g->vertex_label[i] = i;
        g->active[i] = true;
    }
    return g;
}

KernelGraph* kg_create_weighted(int n, int* weights) {
    KernelGraph* g = kg_create(n);
    if (!g) return NULL;
    g->vertex_weight = malloc(n * sizeof(int));
    if (!g->vertex_weight) { kg_free(g); return NULL; }
    for (int i = 0; i < n; i++)
        g->vertex_weight[i] = weights ? weights[i] : 1;
    return g;
}

KernelGraph* kg_clone(const KernelGraph* src) {
    if (!src) return NULL;
    KernelGraph* g = kg_create(src->n);
    if (!g) return NULL;
    g->m = src->m;
    g->max_degree = src->max_degree;
    for (int i = 0; i < src->n; i++) {
        g->degrees[i] = src->degrees[i];
        g->vertex_label[i] = src->vertex_label[i];
        g->active[i] = src->active[i];
        g->in_cover[i] = src->in_cover[i];
        for (int j = 0; j < src->n; j++)
            g->adj[i][j] = src->adj[i][j];
        for (int j = 0; j <= src->adj_list[i][0]; j++)
            g->adj_list[i][j] = src->adj_list[i][j];
    }
    return g;
}

void kg_free(KernelGraph* g) {
    if (!g) return;
    if (g->adj) {
        for (int i = 0; i < g->n; i++) free(g->adj[i]);
        free(g->adj);
    }
    if (g->adj_list) {
        for (int i = 0; i < g->n; i++) free(g->adj_list[i]);
        free(g->adj_list);
    }
    free(g->degrees);
    free(g->vertex_label);
    free(g->vertex_weight);
    free(g->active);
    free(g->in_cover);
    free(g);
}

void kg_add_edge(KernelGraph* g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->n || v >= g->n || u == v) return;
    if (g->adj[u][v]) return;
    g->adj[u][v] = g->adj[v][u] = 1;
    g->m++;
    g->adj_list[u][++g->adj_list[u][0]] = v;
    g->adj_list[v][++g->adj_list[v][0]] = u;
    g->degrees[u] = g->adj_list[u][0];
    g->degrees[v] = g->adj_list[v][0];
    if (g->degrees[u] > g->max_degree) g->max_degree = g->degrees[u];
    if (g->degrees[v] > g->max_degree) g->max_degree = g->degrees[v];
}

/* Remove vertex v from graph (mark inactive, remove incident edges).
   Used in reduction rules to shrink the instance. */
void kg_remove_vertex(KernelGraph* g, int v) {
    if (!g || v < 0 || v >= g->n || !g->active[v]) return;
    g->active[v] = false;
    /* Remove all incident edges from degrees of neighbors */
    for (int j = 1; j <= g->adj_list[v][0]; j++) {
        int nb = g->adj_list[v][j];
        if (g->active[nb]) {
            g->adj[v][nb] = g->adj[nb][v] = 0;
            g->degrees[nb]--;
            g->m--;
        }
    }
    g->degrees[v] = 0;
    g->adj_list[v][0] = 0;
}

void kg_compute_degrees(KernelGraph* g) {
    if (!g) return;
    g->max_degree = 0;
    for (int v = 0; v < g->n; v++) {
        if (!g->active[v]) continue;
        int deg = 0;
        for (int j = 1; j <= g->adj_list[v][0]; j++)
            if (g->active[g->adj_list[v][j]]) deg++;
        g->degrees[v] = deg;
        if (deg > g->max_degree) g->max_degree = deg;
    }
}

int kg_count_active_vertices(const KernelGraph* g) {
    if (!g) return 0;
    int cnt = 0;
    for (int i = 0; i < g->n; i++)
        if (g->active[i]) cnt++;
    return cnt;
}

int kg_count_edges(const KernelGraph* g) {
    if (!g) return 0;
    int cnt = 0;
    for (int i = 0; i < g->n; i++)
        for (int j = i + 1; j < g->n; j++)
            if (g->active[i] && g->active[j] && g->adj[i][j]) cnt++;
    return cnt;
}

void kg_print(const KernelGraph* g) {
    if (!g) { printf("KernelGraph(NULL)\n"); return; }
    printf("KernelGraph: n=%d, m=%d, maxdeg=%d\n", g->n, g->m, g->max_degree);
    printf("  active vertices: ");
    for (int i = 0; i < g->n; i++)
        if (g->active[i]) printf("%d ", i);
    printf("\n  in_cover: ");
    for (int i = 0; i < g->n; i++)
        if (g->in_cover[i]) printf("%d ", i);
    printf("\n");
}

void kg_print_summary(const KernelGraph* g) {
    if (!g) return;
    int active = kg_count_active_vertices(g);
    printf("[KernelGraph] |V|=%d (active=%d) |E|=%d maxdeg=%d\n",
           g->n, active, g->m, g->max_degree);
}

/* ============================================================================
 * L1/L3: KernelResult Tracking
 * ============================================================================ */

KernelResult* kr_create(int on, int om, int ok) {
    KernelResult* r = calloc(1, sizeof(KernelResult));
    if (!r) return NULL;
    r->original_n = on;
    r->original_m = om;
    r->original_k = ok;
    r->reduction_ratio = 1.0;
    r->time_seconds = 0.0;
    return r;
}

void kr_free(KernelResult* r) { free(r); }

void kr_record_reduction(KernelResult* r, ReductionRuleType t) {
    if (!r) return;
    r->total_reductions++;
    if (t < 10) r->reduction_by_rule[t]++;
}

void kr_print(const KernelResult* r) {
    if (!r) return;
    printf("KernelResult:\n");
    printf("  Original: n=%d m=%d k=%d\n", r->original_n, r->original_m, r->original_k);
    printf("  Kernel:   n=%d m=%d k=%d\n", r->kernel_n, r->kernel_m, r->kernel_k);
    printf("  Reduction ratio: %.3f\n", r->reduction_ratio);
    printf("  Polynomial kernel: %s", r->is_polynomial ? "YES" : "NO");
    if (r->is_polynomial) printf(" [O(k^%d)]", r->poly_exponent);
    printf("\n  Reductions applied: %d (%d distinct rules)\n",
           r->total_reductions, r->rules_used);
    printf("  Time: %.6f seconds\n", r->time_seconds);
}

/* ============================================================================
 * L2: Reduction Rule Framework
 * ============================================================================ */

ReductionRule* rr_create(const char* name, const char* desc,
                         bool (*apply)(KernelGraph*, int*),
                         ReductionRuleType type, int priority) {
    ReductionRule* rule = calloc(1, sizeof(ReductionRule));
    if (!rule) return NULL;
    rule->name = strdup(name);
    rule->description = strdup(desc);
    rule->apply = apply;
    rule->type = type;
    rule->priority = priority;
    rule->applications = 0;
    return rule;
}

void rr_free(ReductionRule* rule) {
    if (!rule) return;
    free(rule->name);
    free(rule->description);
    free(rule);
}

void rr_print(const ReductionRule* rule) {
    if (!rule) return;
    printf("ReductionRule[%d] \"%s\": %s (applied %d times)\n",
           rule->priority, rule->name, rule->description, rule->applications);
}

/* ============================================================================
 * L2: Core Reduction Rules for Vertex Cover
 * ============================================================================
 * These are the basic (Buss) reduction rules that form the foundation
 * of kernelization theory.
 *
 * Theorem (Buss, 1989): For Vertex Cover parameterized by k:
 *   R1 (High-Degree Rule): If deg(v) > k, then v must be in any
 *       vertex cover of size <= k. Safe reduction: add v to cover,
 *       delete v, decrement k.
 *   R2 (Degree-1 Rule / Clean-up): If deg(v) == 1, it is never
 *       beneficial to take the leaf. Safe reduction: take its neighbor,
 *       delete both.
 *   R3 (Isolated Vertex): If deg(v) == 0, delete v.
 *
 * Result: Kernel of size O(k^2) vertices and O(k^2) edges.
 * ============================================================================ */

/* RULE_DEGREE_ONE: Leaf reduction rule.
   For a leaf v with neighbor u, it is always optimal to take u
   (never v alone). Delete v and add u to cover.
   Knowledge point: leaf-removal is a safe reduction for Vertex Cover. */
static bool rule_degree_one(KernelGraph* g, int* k) {
    if (!g || !k) return false;
    bool applied = false;
    for (int v = 0; v < g->n; v++) {
        if (!g->active[v] || g->in_cover[v]) continue;
        if (g->degrees[v] != 1) continue;
        /* Find the single neighbor */
        int nb = -1;
        for (int j = 1; j <= g->adj_list[v][0]; j++) {
            int cand = g->adj_list[v][j];
            if (g->active[cand]) { nb = cand; break; }
        }
        if (nb < 0) continue;
        /* Take neighbor into cover, delete both */
        g->in_cover[nb] = true;
        kg_remove_vertex(g, nb);
        kg_remove_vertex(g, v);
        if (*k > 0) (*k)--;
        applied = true;
    }
    return applied;
}

/* RULE_HIGH_DEGREE: If deg(v) > k, v must be in the cover.
   (Otherwise, we'd need to cover >k incident edges with at most k-1 vertices,
    impossible since each other vertex covers at most 1 incident edge.) */
static bool rule_high_degree(KernelGraph* g, int* k) {
    if (!g || !k) return false;
    bool applied = false;
    for (int v = 0; v < g->n; v++) {
        if (!g->active[v] || g->in_cover[v]) continue;
        if (g->degrees[v] > *k) {
            g->in_cover[v] = true;
            kg_remove_vertex(g, v);
            (*k)--;
            applied = true;
            if (*k < 0) return false; /* NO instance */
        }
    }
    return applied;
}

/* RULE_ISOLATED_VERTEX: Vertices with no edges are irrelevant. */
static bool rule_isolated_vertex(KernelGraph* g, int* k) {
    if (!g) return false;
    bool applied = false;
    (void)k;
    for (int v = 0; v < g->n; v++) {
        if (!g->active[v]) continue;
        if (g->degrees[v] == 0) {
            kg_remove_vertex(g, v);
            applied = true;
        }
    }
    return applied;
}

/* RULE_DEGREE_TWO_FOLD: Degree-2 folding (Chen, Kanj, Jia 2000).
   If a vertex v has exactly 2 neighbors u and w and uv, uw are the only edges
   incident to v, then we can fold v: if u and w are not adjacent, contract v
   with u, keeping edge uw with appropriate weight.
   If u and w are adjacent, then take u and w into cover.
   Knowledge point: degree-2 folding for improved kernel O(k^2) edges. */
static bool rule_degree_two_fold(KernelGraph* g, int* k) {
    if (!g || !k) return false;
    bool applied = false;
    for (int v = 0; v < g->n; v++) {
        if (!g->active[v] || g->in_cover[v]) continue;
        if (g->degrees[v] != 2) continue;
        /* Find the two neighbors */
        int nb[2]; int ni = 0;
        for (int j = 1; j <= g->adj_list[v][0]; j++) {
            int cand = g->adj_list[v][j];
            if (g->active[cand]) { nb[ni++] = cand; if (ni == 2) break; }
        }
        if (ni < 2) continue;
        int u = nb[0], w = nb[1];
        if (g->adj[u][w]) {
            /* Triangle: u-w is edge, v connected to both.
               Any vertex cover must pick at least 2 of {u,v,w}.
               Picking u and w is always optimal. */
            if (!g->in_cover[u] && *k > 0) {
                g->in_cover[u] = true;
                kg_remove_vertex(g, u);
                (*k)--;
            }
            if (!g->in_cover[w] && *k > 0) {
                g->in_cover[w] = true;
                kg_remove_vertex(g, w);
                (*k)--;
            }
            kg_remove_vertex(g, v);
        } else {
            /* Non-triangle: fold v. If we don't take u or w, we must take v.
               Equivalent: remove v, add edge uw, reduce k by 1 (for v).
               Simplified: just remove v and connect u-w. */
            kg_remove_vertex(g, v);
            kg_add_edge(g, u, w);
            if (*k > 0) (*k)--;
        }
        applied = true;
    }
    return applied;
}

/* ============================================================================
 * L5: Buss Kernel for Vertex Cover
 * ============================================================================
 * Buss kernel (1989): Exhaustively apply R1 (high-degree) and R2 (clean-up).
 *
 * Result: Either k < 0 (NO instance), or the kernel has at most
 *   k^2 + k vertices and k^2 edges.
 *
 * Proof: After exhaustive application:
 *   - Each vertex has degree <= k (otherwise R1 applies).
 *   - Take any vertex cover of size <= k. It can cover at most k^2 edges.
 *   - Any edge not incident to the cover would be uncovered. So G has
 *     at most k^2 edges.
 *   - In a graph with max_degree <= k and k^2 edges, there are at most
 *     k^2 + k vertices (k vertices in cover + k^2 edges from cover vertices).
 * ============================================================================ */

bool kernel_buss_vertex_cover(KernelGraph* g, int k, KernelGraph** kernel, int* kernel_k) {
    if (!g || k < 0) return false;
    KernelGraph* wg = kg_clone(g);
    if (!wg) return false;
    int wk = k;

    /* Exhaustively apply reduction rules */
    bool changed = true;
    while (changed) {
        changed = false;
        if (rule_high_degree(wg, &wk)) changed = true;
        if (wk < 0) { kg_free(wg); return false; }
        if (rule_degree_one(wg, &wk)) changed = true;
        if (rule_degree_two_fold(wg, &wk)) changed = true;
        if (rule_isolated_vertex(wg, NULL)) changed = true;
    }

    /* Build kernel from remaining active vertices */
    int n_active = kg_count_active_vertices(wg);
    int* old_to_new = calloc(wg->n, sizeof(int));
    for (int i = 0; i < wg->n; i++) old_to_new[i] = -1;
    int idx = 0;
    for (int v = 0; v < wg->n; v++)
        if (wg->active[v]) old_to_new[v] = idx++;

    KernelGraph* ker = kg_create(n_active);
    for (int u = 0; u < wg->n; u++) {
        if (old_to_new[u] < 0) continue;
        for (int v = u + 1; v < wg->n; v++) {
            if (old_to_new[v] < 0) continue;
            if (wg->adj[u][v])
                kg_add_edge(ker, old_to_new[u], old_to_new[v]);
        }
    }
    kg_compute_degrees(ker);

    if (kernel) *kernel = ker; else kg_free(ker);
    if (kernel_k) *kernel_k = wk;
    free(old_to_new);
    kg_free(wg);
    return true;
}

/* ============================================================================
 * L5: Nemhauser-Trotter Kernel (LP-based)
 * ============================================================================
 * Nemhauser-Trotter Theorem (1975): The Vertex Cover LP
 *   min sum x_v  s.t.  x_u + x_v >= 1 for all uv in E, 0 <= x_v <= 1
 * has a half-integral optimal solution (each x_v in {0, 1/2, 1}).
 *
 * Partition vertices:
 *   V_0 = {v : x_v = 0}
 *   V_{1/2} = {v : x_v = 1/2}
 *   V_1 = {v : x_v = 1}
 *
 * Then:
 *   1. V_0 is an independent set, V_1 is a vertex cover of G[V_0 union V_1].
 *   2. OPT(G) = |V_1| + OPT(G[V_{1/2}]).
 *   3. Kernel: G' = G[V_{1/2}], k' = k - |V_1|.
 *   4. |V_{1/2}| <= 2 * OPT(G[V_{1/2}]) <= 2*k'.
 *
 * Thus, the NT kernel has at most 2k vertices. This is optimal since
 * no kernel with (2-eps)k vertices exists unless P=NP.
 *
 * Simplified implementation: uses bipartite matching on the bipartite
 * double cover to approximate the LP solution.
 * ============================================================================ */

bool kernel_nemhauser_trotter(KernelGraph* g, int k, KernelGraph** kernel, int* kernel_k) {
    if (!g || k < 0) return false;
    /* Build bipartite double cover: L = V, R = V'.
       For each edge uv in G, add edges: (u_L, v_R') and (v_L, u_R').
       Find minimum vertex cover in bipartite graph via maximum matching.
       Konig's theorem: |min VC| = |max matching| in bipartite graphs. */
    int n = g->n;
    int total = 2 * n; /* L: 0..n-1, R: n..2n-1 */

    BipartiteGraph* bg = bg_create(n, n);
    if (!bg) return false;
    for (int u = 0; u < n; u++) {
        if (!g->active[u]) continue;
        for (int v = u + 1; v < n; v++) {
            if (!g->active[v]) continue;
            if (g->adj[u][v]) {
                bg_add_edge(bg, u, v);  /* u_L - v_R' */
                bg_add_edge(bg, v, u);  /* v_L - u_R' */
            }
        }
    }

    int* matchL = malloc(n * sizeof(int));
    int* matchR = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) { matchL[i] = -1; matchR[i] = -1; }
    (void)bg_max_matching(bg, matchL, matchR);

    /* Compute min vertex cover from max matching:
       For each unmatched vertex in L, explore alternating paths.
       Vertices reachable from unmatched L are NOT in cover (L side)
       and ARE in cover (R side).
       In the double cover, this partitions V into V_0, V_{1/2}, V_1. */
    bool* visitedL = calloc(n, sizeof(bool));
    bool* visitedR = calloc(n, sizeof(bool));
    int* queue = malloc(total * sizeof(int));
    int qh = 0, qt = 0;

    /* Start from unmatched L vertices */
    for (int i = 0; i < n; i++) {
        if (matchL[i] < 0) {
            visitedL[i] = true;
            queue[qt++] = i;
        }
    }

    /* BFS following alternating paths */
    while (qh < qt) {
        int u = queue[qh++];
        if (u < n) {
            /* u is in L; follow non-matching edges to R */
            for (int j = 1; j <= g->adj_list[u][0]; j++) {
                int v = g->adj_list[u][j];
                if (matchL[u] != v && !visitedR[v]) {
                    visitedR[v] = true;
                    queue[qt++] = v + n; /* encode as R vertex */
                }
            }
        } else {
            /* u is in R (encoded as v+n); follow matching edge to L */
            int r = u - n;
            for (int v = 0; v < n; v++) {
                if (matchL[v] == r && !visitedL[v]) {
                    visitedL[v] = true;
                    queue[qt++] = v;
                }
            }
        }
    }

    /* Partition:
       V_0 = L not visited (corresponds to LP value 0)
       V_1 = R visited (corresponds to LP value 1)
       V_{1/2} = rest (corresponds to LP value 1/2) */
    bool* is_V0 = calloc(n, sizeof(bool));
    bool* is_V1 = calloc(n, sizeof(bool));
    int v1_count = 0;
    for (int v = 0; v < n; v++) {
        if (!g->active[v]) continue;
        if (!visitedL[v]) { is_V0[v] = true; }  /* V_0 */
        else if (visitedR[v]) { is_V1[v] = true; v1_count++; }  /* V_1 */
        /* else: V_{1/2} */
    }

    int new_k = k - v1_count;
    if (new_k < 0) {
        free(matchL); free(matchR); free(visitedL); free(visitedR);
        free(queue); free(is_V0); free(is_V1); bg_free(bg);
        return false; /* NO instance */
    }

    /* Build kernel from V_{1/2} vertices */
    int n_half = 0;
    for (int v = 0; v < n; v++)
        if (g->active[v] && !is_V0[v] && !is_V1[v]) n_half++;

    int* old_to_new = calloc(n, sizeof(int));
    for (int i = 0; i < n; i++) old_to_new[i] = -1;
    int idx = 0;
    for (int v = 0; v < n; v++)
        if (g->active[v] && !is_V0[v] && !is_V1[v])
            old_to_new[v] = idx++;

    KernelGraph* ker = kg_create(n_half);
    for (int u = 0; u < n; u++) {
        if (old_to_new[u] < 0) continue;
        for (int v = u + 1; v < n; v++) {
            if (old_to_new[v] < 0) continue;
            if (g->adj[u][v])
                kg_add_edge(ker, old_to_new[u], old_to_new[v]);
        }
    }
    kg_compute_degrees(ker);

    if (kernel) *kernel = ker; else kg_free(ker);
    if (kernel_k) *kernel_k = new_k;

    free(matchL); free(matchR); free(visitedL); free(visitedR);
    free(queue); free(is_V0); free(is_V1); free(old_to_new);
    bg_free(bg);
    return true;
}

/* ============================================================================
 * L2: Exhaustive Rule Application Framework
 * ============================================================================ */

bool kernel_reduce_exhaustive(KernelGraph* g, int* k, ReductionRule** rules,
                              int num_rules, KernelGraph** kernel) {
    if (!g || !k || !rules || num_rules <= 0) return false;
    KernelGraph* wg = kg_clone(g);
    if (!wg) return false;

    bool changed = true;
    while (changed) {
        changed = false;
        /* Apply rules in priority order (bubble-sort by priority) */
        for (int i = 0; i < num_rules; i++) {
            for (int j = i + 1; j < num_rules; j++) {
                if (rules[j]->priority > rules[i]->priority) {
                    ReductionRule* tmp = rules[i];
                    rules[i] = rules[j];
                    rules[j] = tmp;
                }
            }
        }
        for (int r = 0; r < num_rules; r++) {
            if (rules[r]->apply(wg, k)) {
                rules[r]->applications++;
                changed = true;
                if (*k < 0) { kg_free(wg); return false; }
                break; /* restart from highest priority */
            }
        }
    }

    if (kernel) *kernel = wg;
    else kg_free(wg);
    return true;
}

/* Verify that (original, orig_k) and (kernel, kernel_k) are equivalent
   YES/NO instances for Vertex Cover.
   Simplified check: verify that the reduction preserves the answer using
   the 2-approximation guarantee: the greedy matching bound. */
bool kernel_verify_equivalence(const KernelGraph* original, int orig_k,
                               const KernelGraph* kernel, int kernel_k) {
    if (!original || !kernel) return false;
    /* If original has vertex cover <= orig_k, then kernel should have
       vertex cover <= kernel_k, and vice versa.
       We check using the greedy maximal matching lower bound:
       if |maximal_matching| > parameter, then NO. */
    Matching* m_orig = match_greedy(original);
    Matching* m_kern = match_greedy(kernel);
    if (!m_orig || !m_kern) {
        if (m_orig) match_free(m_orig);
        if (m_kern) match_free(m_kern);
        return false;
    }
    bool orig_no = (m_orig->size > orig_k);
    bool kern_no = (m_kern->size > kernel_k);
    bool result = (orig_no == kern_no);
    match_free(m_orig);
    match_free(m_kern);
    return result;
}

/* ============================================================================
 * L4: Kernel Size Bound Functions
 * ============================================================================ */

void kernel_analyze_quality(const KernelResult* r) {
    if (!r) return;
    printf("Kernel Quality Analysis:\n");
    printf("  Reduction ratio: %.2fx (%.1f%% reduced)\n",
           r->reduction_ratio,
           (1.0 - r->reduction_ratio) * 100.0);
    printf("  Polynomial: %s", r->is_polynomial ? "YES" : "NO");
    if (r->is_polynomial) printf(", exponent=%d", r->poly_exponent);
    printf("\n  Rules applied: %d total, %d distinct types\n",
           r->total_reductions, r->rules_used);
    printf("  Tightness: ");
    if (r->reduction_ratio < 0.01) printf("Excellent reduction\n");
    else if (r->reduction_ratio < 0.1) printf("Good reduction\n");
    else if (r->reduction_ratio < 0.5) printf("Moderate reduction\n");
    else printf("Minimal reduction\n");
}

int kernel_compute_size_bound(int k, const char* method) {
    if (!method) return k * k;
    if (!strcmp(method, "buss"))  return k * k + k;
    if (!strcmp(method, "nt"))    return 2 * k;
    if (!strcmp(method, "crown")) return 3 * k;
    if (!strcmp(method, "fvs"))   return 4 * k * k;
    return k * k;
}

int kernel_size_bound_buss(int k)          { return k * k + k; }
int kernel_size_bound_nt(int k)            { return 2 * k; }
int kernel_size_bound_crown(int k)         { return 3 * k; }
int kernel_size_bound_sunflower(int k, int d) {
    /* Upper bound: (k+1)! * (d-1)^(k+1) sets. For vertices: d * bound. */
    long long f = 1;
    for (int i = 2; i <= k + 1; i++) f *= i; /* factorial */
    long long bound = f;
    for (int i = 0; i < k + 1; i++) bound *= (d - 1);
    return (int)(bound < 1000000 ? bound : 1000000);
}
int kernel_size_bound_feedback_vertex(int k) { return 4 * k * k; }

void kernel_print_methods(void) {
    printf("Kernelization Methods for Vertex Cover:\n");
    printf("  Buss (1989):          O(k^2) vertices\n");
    printf("    - High-degree rule: if deg(v) > k, v in cover\n");
    printf("    - Clean-up: remove isolated vertices\n");
    printf("  Nemhauser-Trotter (1975): 2k vertices [OPTIMAL]\n");
    printf("    - LP relaxation: half-integrality\n");
    printf("  Crown Reduction (2004):   3k vertices\n");
    printf("    - Crown decomposition via matching\n");
    printf("  Sunflower Lemma (1960): O(k^d) for d-Hitting Set\n");
    printf("    - Erdos-Rado sunflower detection\n");
    printf("  LP Relaxation: various bounds via duality\n");
    printf("\nKnown lower bounds (no poly kernel unless NP in coNP/poly):\n");
    printf("  k-PATH, k-CYCLE, DOMINATING SET (general)\n");
}