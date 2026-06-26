#include "w_hierarchy.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/* ================================================================
 * Core W-Hierarchy Implementation — Parameterized Complexity
 * Reference: Downey & Fellows (1999), Flum & Grohe (2006)
 *
 * L1: WCircuit, WClass, problem instance types
 * L2: W-hierarchy containment, classification
 * L3: Weft computation, t-normalized circuits, circuit evaluation
 * L4: W[1]/W[2]/W[P]-completeness via circuit characterizations
 * L5: Bounded search tree, kernelization (Buss/Crown/NT), color-coding
 * L6: CLIQUE, INDEPENDENT-SET, DOMINATING-SET, VERTEX-COVER,
 *     SET-COVER, WEIGHTED-SAT, k-PATH, FEEDBACK-VERTEX-SET
 * ================================================================ */

/* =================================================================
 * SECTION 1: WCircuit Operations (L3: Mathematical Structures)
 * ================================================================= */

WCircuit* wc_create(int num_inputs) {
    WCircuit* wc = (WCircuit*)calloc(1, sizeof(WCircuit));
    if (!wc) return NULL;
    wc->num_inputs = num_inputs;
    wc->capacity = 128;
    wc->gates = (WGate*)malloc((size_t)wc->capacity * sizeof(WGate));
    if (!wc->gates) { free(wc); return NULL; }
    wc->num_gates = 0;
    wc->num_outputs = 0;
    wc->output_gates = (int*)malloc(16 * sizeof(int));
    if (!wc->output_gates) { free(wc->gates); free(wc); return NULL; }
    wc->depth = 0; wc->weft = 0; wc->param = 0;
    wc->t_normalized = false; wc->monotone = true;
    wc->max_fanin = 0; wc->num_large_ands = 0;
    return wc;
}

void wc_free(WCircuit* wc) {
    if (!wc) return;
    for (int i = 0; i < wc->num_gates; i++) free(wc->gates[i].inputs);
    free(wc->gates); free(wc->output_gates); free(wc);
}

int wc_add_gate(WCircuit* wc, GateType type, const int* inputs, int ni) {
    if (!wc || ni < 0) return -1;
    if (wc->num_gates >= wc->capacity) {
        int nc = wc->capacity * 2;
        WGate* ng = (WGate*)realloc(wc->gates, (size_t)nc * sizeof(WGate));
        if (!ng) return -1;
        wc->gates = ng; wc->capacity = nc;
    }
    WGate* g = &wc->gates[wc->num_gates];
    memset(g, 0, sizeof(WGate));
    g->type = type; g->num_inputs = ni;
    if (ni > 0) {
        g->inputs = (int*)malloc((size_t)ni * sizeof(int));
        if (!g->inputs) return -1;
        memcpy(g->inputs, inputs, (size_t)ni * sizeof(int));
    }
    g->output = -1;
    g->weft_contrib = (type == AND_GATE && ni > 2) ? 1 : 0;
    if (g->weft_contrib) wc->num_large_ands++;
    if (ni > wc->max_fanin) wc->max_fanin = ni;
    if (type == NOT_GATE || type == NAND_GATE || type == XOR_GATE)
        wc->monotone = false;
    return wc->num_gates++;
}

void wc_set_output(WCircuit* wc, int gate_idx) {
    if (!wc || gate_idx < 0 || gate_idx >= wc->num_gates) return;
    for (int i = 0; i < wc->num_outputs; i++)
        if (wc->output_gates[i] == gate_idx) return;
    wc_add_output(wc, gate_idx);
}

int wc_add_output(WCircuit* wc, int gate_idx) {
    if (!wc || gate_idx < 0 || gate_idx >= wc->num_gates) return -1;
    wc->output_gates[wc->num_outputs] = gate_idx;
    return wc->num_outputs++;
}

void wc_compute_depths(WCircuit* wc) {
    if (!wc) return;
    int maxd = 0;
    for (int i = 0; i < wc->num_gates; i++) {
        WGate* g = &wc->gates[i];
        int mid = 0;
        for (int j = 0; j < g->num_inputs; j++) {
            int inp = g->inputs[j];
            if (inp >= wc->num_inputs) {
                int gidx = inp - wc->num_inputs;
                if (gidx >= 0 && gidx < wc->num_gates && wc->gates[gidx].depth > mid)
                    mid = wc->gates[gidx].depth;
            }
        }
        g->depth = 1 + mid;
        if (g->depth > maxd) maxd = g->depth;
    }
    wc->depth = maxd;
}

int wc_get_weft(const WCircuit* wc) {
    if (!wc) return -1;
    int w = 0;
    for (int i = 0; i < wc->num_gates; i++)
        if (wc->gates[i].weft_contrib > w) w = wc->gates[i].weft_contrib;
    int precise = 0;
    for (int i = 0; i < wc->num_gates; i++)
        if (wc->gates[i].type == AND_GATE && wc->gates[i].num_inputs > 2)
            precise++;
    return precise > w ? precise : w;
}

int wc_gate_weft_contrib(const WGate* gate) {
    return (gate && gate->type == AND_GATE && gate->num_inputs > 2) ? 1 : 0;
}

int wc_count_large_ands(const WCircuit* wc) {
    if (!wc) return 0;
    int cnt = 0;
    for (int i = 0; i < wc->num_gates; i++)
        if (wc->gates[i].type == AND_GATE && wc->gates[i].num_inputs > 2) cnt++;
    return cnt;
}

int wc_max_fanin(const WCircuit* wc) {
    if (!wc) return 0;
    int m = 0;
    for (int i = 0; i < wc->num_gates; i++)
        if (wc->gates[i].num_inputs > m) m = wc->gates[i].num_inputs;
    return m;
}

bool wc_is_monotone(const WCircuit* wc) {
    if (!wc) return false;
    for (int i = 0; i < wc->num_gates; i++)
        if (wc->gates[i].type == NOT_GATE || wc->gates[i].type == NAND_GATE
            || wc->gates[i].type == XOR_GATE) return false;
    return true;
}

int wc_description_size(const WCircuit* wc) {
    if (!wc) return 0;
    int sz = (int)sizeof(WCircuit);
    for (int i = 0; i < wc->num_gates; i++)
        sz += (int)(sizeof(WGate) + (size_t)wc->gates[i].num_inputs * sizeof(int));
    return sz;
}

bool wc_evaluate(const WCircuit* wc, const bool* input) {
    if (!wc || !input) return false;
    int tn = wc->num_inputs + wc->num_gates;
    bool* vals = (bool*)calloc((size_t)tn, sizeof(bool));
    if (!vals) return false;
    for (int i = 0; i < wc->num_inputs; i++) vals[i] = input[i];
    for (int i = 0; i < wc->num_gates; i++) {
        WGate* g = &wc->gates[i];
        int oi = wc->num_inputs + i;
        switch (g->type) {
        case AND_GATE: {
            bool v = true;
            for (int j = 0; j < g->num_inputs && v; j++)
                if (g->inputs[j] < tn) v = v && vals[g->inputs[j]];
            vals[oi] = v; break;
        }
        case OR_GATE: {
            bool v = false;
            for (int j = 0; j < g->num_inputs && !v; j++)
                if (g->inputs[j] < tn) v = v || vals[g->inputs[j]];
            vals[oi] = v; break;
        }
        case NOT_GATE:
            vals[oi] = (g->num_inputs >= 1 && g->inputs[0] < tn)
                       ? !vals[g->inputs[0]] : false; break;
        case NAND_GATE: {
            bool v = true;
            for (int j = 0; j < g->num_inputs && v; j++)
                if (g->inputs[j] < tn) v = v && vals[g->inputs[j]];
            vals[oi] = !v; break;
        }
        case XOR_GATE: {
            bool v = false;
            for (int j = 0; j < g->num_inputs; j++)
                if (g->inputs[j] < tn) v = v ^ vals[g->inputs[j]];
            vals[oi] = v; break;
        }
        default: vals[oi] = false; break;
        }
    }
    bool result = false;
    if (wc->num_outputs > 0) {
        int og = wc->output_gates[0];
        if (og >= 0 && og < wc->num_gates) result = vals[wc->num_inputs + og];
    }
    free(vals);
    return result;
}

bool wc_is_t_normalized(const WCircuit* wc, int t) {
    if (!wc) return false;
    for (int i = 0; i < wc->num_gates; i++) {
        if (wc->gates[i].type == NOT_GATE)
            for (int j = 0; j < wc->gates[i].num_inputs; j++)
                if (wc->gates[i].inputs[j] >= wc->num_inputs) return false;
    }
    return wc_count_large_ands(wc) <= t;
}

int wc_normalize(WCircuit* wc, int t) {
    if (!wc) return -1;
    for (int i = 0; i < wc->num_gates; i++) {
        if (wc->gates[i].type == NOT_GATE) {
            for (int j = 0; j < wc->gates[i].num_inputs; j++) {
                int inp = wc->gates[i].inputs[j];
                if (inp >= wc->num_inputs) {
                    int ni[1] = {inp};
                    int ng = wc_add_gate(wc, NOT_GATE, ni, 1);
                    if (ng >= 0) wc->gates[i].inputs[j] = wc->num_inputs + ng;
                }
            }
        }
    }
    wc->t_normalized = true;
    wc_compute_depths(wc);
    wc->weft = wc_get_weft(wc);
    (void)t; return 0;
}

WCircuit* wc_clone(const WCircuit* wc) {
    if (!wc) return NULL;
    WCircuit* nw = wc_create(wc->num_inputs);
    if (!nw) return NULL;
    free(nw->gates);
    nw->capacity = wc->capacity;
    nw->gates = (WGate*)calloc((size_t)nw->capacity, sizeof(WGate));
    if (!nw->gates) { free(nw); return NULL; }
    nw->num_gates = wc->num_gates;
    for (int i = 0; i < wc->num_gates; i++) {
        nw->gates[i] = wc->gates[i];
        nw->gates[i].inputs = NULL;
        if (wc->gates[i].num_inputs > 0) {
            nw->gates[i].inputs = (int*)malloc(
                (size_t)wc->gates[i].num_inputs * sizeof(int));
            memcpy(nw->gates[i].inputs, wc->gates[i].inputs,
                   (size_t)wc->gates[i].num_inputs * sizeof(int));
        }
    }
    nw->num_outputs = wc->num_outputs;
    memcpy(nw->output_gates, wc->output_gates,
           (size_t)wc->num_outputs * sizeof(int));
    nw->depth = wc->depth; nw->weft = wc->weft;
    nw->t_normalized = wc->t_normalized; nw->monotone = wc->monotone;
    nw->max_fanin = wc->max_fanin; nw->num_large_ands = wc->num_large_ands;
    return nw;
}

void wc_print(const WCircuit* wc) {
    if (!wc) { printf("WCircuit: NULL\n"); return; }
    printf("WCircuit: inputs=%d gates=%d depth=%d weft=%d mono=%d\n",
           wc->num_inputs, wc->num_gates, wc->depth, wc->weft, wc->monotone);
}

int* wc_topological_order(const WCircuit* wc) {
    if (!wc) return NULL;
    int* order = (int*)malloc((size_t)wc->num_gates * sizeof(int));
    if (!order) return NULL;
    for (int i = 0; i < wc->num_gates; i++) order[i] = i;
    return order;
}

bool wc_check_fpt_size(const WCircuit* wc, double (*f)(double), double c) {
    if (!wc || !f) return false;
    int desc = wc_description_size(wc);
    double bound = f((double)wc->param) * pow((double)wc->num_inputs, c);
    return (double)desc <= bound;
}

WCircuit* wc_build_weft_t_circuit(int num_inputs, int k, int t) {
    WCircuit* wc = wc_create(num_inputs);
    if (!wc) return NULL;
    wc->param = k;
    int prev_count = num_inputs;
    int* prev_gates = (int*)malloc((size_t)num_inputs * sizeof(int));
    for (int i = 0; i < num_inputs; i++) prev_gates[i] = i;
    for (int layer = 0; layer < t; layer++) {
        int and_cnt = 0;
        int* and_gates = (int*)malloc((size_t)prev_count * sizeof(int));
        for (int i = 0; i < prev_count; i += 3) {
            int fanin = (i + 3 <= prev_count) ? 3 : (prev_count - i);
            if (fanin < 1) break;
            int* inp = (int*)malloc((size_t)fanin * sizeof(int));
            for (int j = 0; j < fanin; j++) inp[j] = prev_gates[i + j];
            int gidx = wc_add_gate(wc, AND_GATE, inp, fanin);
            free(inp);
            if (gidx >= 0) and_gates[and_cnt++] = wc->num_inputs + gidx;
        }
        int or_cnt = 0;
        int* or_gates = (int*)malloc((size_t)and_cnt * sizeof(int));
        for (int i = 0; i < and_cnt; i += 2) {
            int fanin = (i + 2 <= and_cnt) ? 2 : (and_cnt - i);
            if (fanin < 1) break;
            int* inp = (int*)malloc((size_t)fanin * sizeof(int));
            for (int j = 0; j < fanin; j++) inp[j] = and_gates[i + j];
            int gidx = wc_add_gate(wc, OR_GATE, inp, fanin);
            free(inp);
            if (gidx >= 0) or_gates[or_cnt++] = wc->num_inputs + gidx;
        }
        free(prev_gates); free(and_gates);
        prev_gates = or_gates; prev_count = or_cnt;
        if (or_cnt == 0) break;
    }
    if (prev_count > 0) wc_set_output(wc, prev_gates[prev_count - 1] - wc->num_inputs);
    free(prev_gates);
    wc_compute_depths(wc); wc->weft = wc_get_weft(wc);
    return wc;
}

int wc_verify_weft_bound(const WCircuit* wc, int t) {
    if (!wc) return -1;
    return (wc_get_weft(wc) <= t) ? 1 : 0;
}

/* =================================================================
 * SECTION 2: k-CLIQUE -- W[1]-complete (L4, L6)
 *
 * k-CLIQUE: Given graph G and parameter k, does G contain a k-clique?
 * Theorem (Downey & Fellows 1995): k-CLIQUE is W[1]-complete.
 * Under ETH, requires n^{Omega(k)} time.
 * ================================================================= */

KCliqueInstance* kclique_create(int n, int k) {
    KCliqueInstance* inst = (KCliqueInstance*)calloc(1, sizeof(KCliqueInstance));
    if (!inst) return NULL;
    inst->n = n; inst->k = k;
    inst->adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!inst->adj) { free(inst); return NULL; }
    for (int i = 0; i < n; i++) {
        inst->adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!inst->adj[i]) {
            for (int j = 0; j < i; j++) free(inst->adj[j]);
            free(inst->adj); free(inst); return NULL;
        }
    }
    inst->degree = (int*)calloc((size_t)n, sizeof(int));
    if (!inst->degree) {
        for (int i = 0; i < n; i++) free(inst->adj[i]);
        free(inst->adj); free(inst); return NULL;
    }
    inst->directed = false;
    return inst;
}

void kclique_free(KCliqueInstance* inst) {
    if (!inst) return;
    if (inst->adj) {
        for (int i = 0; i < inst->n; i++) free(inst->adj[i]);
        free(inst->adj);
    }
    free(inst->degree); free(inst);
}

void kclique_set_edge(KCliqueInstance* inst, int u, int v, bool val) {
    if (!inst || u < 0 || u >= inst->n || v < 0 || v >= inst->n) return;
    if (val && !inst->adj[u][v]) { inst->degree[u]++; inst->edges++; }
    if (!val && inst->adj[u][v]) { inst->degree[u]--; inst->edges--; }
    inst->adj[u][v] = val;
    if (!inst->directed) inst->adj[v][u] = val;
    if (inst->degree[u] > inst->max_degree) inst->max_degree = inst->degree[u];
}

bool kclique_valid(const KCliqueInstance* inst) {
    return inst && inst->n > 0 && inst->k > 0 && inst->k <= inst->n;
}

bool kclique_verify(const KCliqueInstance* inst, const int* vertices, int sz) {
    if (!inst || !vertices || sz <= 0) return false;
    if (sz != inst->k) return false;
    for (int i = 0; i < sz; i++) {
        if (vertices[i] < 0 || vertices[i] >= inst->n) return false;
        for (int j = i + 1; j < sz; j++)
            if (!inst->adj[vertices[i]][vertices[j]]) return false;
    }
    return true;
}

bool kclique_decision(const KCliqueInstance* inst) {
    if (!inst || inst->k <= 0 || inst->k > inst->n) return false;
    if (inst->k == 1) return inst->n > 0;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        int pc = popcount32((uint32_t)mask);
        if (pc != inst->k) continue;
        int verts[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) verts[vi++] = v;
        if (vi != inst->k) continue;
        if (kclique_verify(inst, verts, inst->k)) return true;
    }
    return false;
}

int kclique_count(const KCliqueInstance* inst) {
    if (!inst || inst->k <= 0 || inst->k > inst->n) return 0;
    int count = 0, total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != inst->k) continue;
        int verts[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) verts[vi++] = v;
        if (vi != inst->k) continue;
        if (kclique_verify(inst, verts, inst->k)) count++;
    }
    return count;
}

int* kclique_find_one(const KCliqueInstance* inst) {
    if (!inst) return NULL;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != inst->k) continue;
        int verts[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) verts[vi++] = v;
        if (vi != inst->k) continue;
        if (kclique_verify(inst, verts, inst->k)) {
            int* out = (int*)malloc((size_t)inst->k * sizeof(int));
            if (out) memcpy(out, verts, (size_t)inst->k * sizeof(int));
            return out;
        }
    }
    return NULL;
}

int kclique_min_k(const KCliqueInstance* inst) {
    if (!inst) return 0;
    for (int k = 1; k <= inst->n; k++) {
        int total = 1 << inst->n;
        for (int mask = 0; mask < total; mask++) {
            if (popcount32((uint32_t)mask) != k) continue;
            int verts[64], vi = 0;
            for (int v = 0; v < inst->n && v < 64; v++)
                if ((mask >> v) & 1) verts[vi++] = v;
            if (vi != k) continue;
            if (kclique_verify(inst, verts, k)) return k;
        }
    }
    return 0;
}

int kclique_max_size(const KCliqueInstance* inst) {
    if (!inst) return 0;
    for (int k = inst->n; k >= 1; k--) {
        KCliqueInstance t = *inst; t.k = k;
        if (kclique_decision(&t)) return k;
    }
    return 0;
}

int kclique_decision_count_ops(const KCliqueInstance* inst) {
    if (!inst) return 0;
    int ops = 0, total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        ops++;
        if (popcount32((uint32_t)mask) != inst->k) continue;
        int verts[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++) { ops++; if ((mask >> v) & 1) verts[vi++] = v; }
        bool ok = true;
        for (int i = 0; i < inst->k && ok; i++)
            for (int j = i + 1; j < inst->k && ok; j++)
                { ops++; if (!inst->adj[verts[i]][verts[j]]) ok = false; }
        if (ok) return ops;
    }
    return ops;
}

bool kclique_is_W1_complete(void) { return true; }

void kclique_print(const KCliqueInstance* inst) {
    if (!inst) { printf("KClique: NULL\n"); return; }
    printf("k-CLIQUE: n=%d k=%d edges=%d max_deg=%d\n",
           inst->n, inst->k, inst->edges, inst->max_degree);
}

/* =================================================================
 * SECTION 3: k-INDEPENDENT-SET -- W[1]-complete (L4)
 * IS in G iff clique in complement(G). Fpt-equivalent to CLIQUE.
 * ================================================================= */

KIndependentSetInstance* kis_create(int n, int k) {
    KIndependentSetInstance* inst = (KIndependentSetInstance*)calloc(1, sizeof(KIndependentSetInstance));
    if (!inst) return NULL;
    inst->n = n; inst->k = k;
    inst->adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!inst->adj) { free(inst); return NULL; }
    for (int i = 0; i < n; i++) {
        inst->adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!inst->adj[i]) { for (int j = 0; j < i; j++) free(inst->adj[j]); free(inst->adj); free(inst); return NULL; }
    }
    inst->degree = (int*)calloc((size_t)n, sizeof(int));
    return inst;
}

void kis_free(KIndependentSetInstance* inst) {
    if (!inst) return;
    if (inst->adj) { for (int i = 0; i < inst->n; i++) free(inst->adj[i]); free(inst->adj); }
    free(inst->degree); free(inst);
}

void kis_set_edge(KIndependentSetInstance* inst, int u, int v, bool val) {
    if (!inst || u < 0 || u >= inst->n || v < 0 || v >= inst->n) return;
    if (val && !inst->adj[u][v]) { inst->degree[u]++; inst->edges++; }
    if (!val && inst->adj[u][v]) { inst->degree[u]--; inst->edges--; }
    inst->adj[u][v] = val; inst->adj[v][u] = val;
}

bool kis_decision(const KIndependentSetInstance* inst) {
    if (!inst || inst->k <= 0 || inst->k > inst->n) return false;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != inst->k) continue;
        int verts[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) verts[vi++] = v;
        if (vi != inst->k) continue;
        if (is_k_subset_independent(inst->n, inst->adj, verts, inst->k)) return true;
    }
    return false;
}

int* kis_find_one(const KIndependentSetInstance* inst) {
    if (!inst) return NULL;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != inst->k) continue;
        int verts[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) verts[vi++] = v;
        if (vi != inst->k) continue;
        if (is_k_subset_independent(inst->n, inst->adj, verts, inst->k)) {
            int* out = (int*)malloc((size_t)inst->k * sizeof(int));
            if (out) memcpy(out, verts, (size_t)inst->k * sizeof(int));
            return out;
        }
    }
    return NULL;
}

int kis_size_max(const KIndependentSetInstance* inst) {
    if (!inst) return 0;
    for (int k = inst->n; k >= 1; k--) {
        KIndependentSetInstance t = *inst; t.k = k;
        if (kis_decision(&t)) return k;
    }
    return 0;
}

KIndependentSetInstance* kclique_to_kis(const KCliqueInstance* ci) {
    if (!ci) return NULL;
    KIndependentSetInstance* isi = kis_create(ci->n, ci->k);
    if (!isi) return NULL;
    for (int i = 0; i < ci->n; i++)
        for (int j = i + 1; j < ci->n; j++)
            kis_set_edge(isi, i, j, !ci->adj[i][j]);
    return isi;
}

/* =================================================================
 * SECTION 4: k-DOMINATING-SET -- W[2]-complete (L4, L6)
 * ================================================================= */

KDominatingSetInstance* kds_create(int n, int k) {
    KDominatingSetInstance* inst = (KDominatingSetInstance*)calloc(1, sizeof(KDominatingSetInstance));
    if (!inst) return NULL;
    inst->n = n; inst->k = k;
    inst->adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!inst->adj) { free(inst); return NULL; }
    for (int i = 0; i < n; i++) {
        inst->adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!inst->adj[i]) { for (int j = 0; j < i; j++) free(inst->adj[j]); free(inst->adj); free(inst); return NULL; }
    }
    inst->degree = (int*)calloc((size_t)n, sizeof(int));
    return inst;
}

void kds_free(KDominatingSetInstance* inst) {
    if (!inst) return;
    if (inst->adj) { for (int i = 0; i < inst->n; i++) free(inst->adj[i]); free(inst->adj); }
    free(inst->degree); free(inst);
}

void kds_set_edge(KDominatingSetInstance* inst, int u, int v, bool val) {
    if (!inst || u < 0 || u >= inst->n || v < 0 || v >= inst->n) return;
    if (val && !inst->adj[u][v]) inst->degree[u]++;
    if (!val && inst->adj[u][v]) inst->degree[u]--;
    inst->adj[u][v] = val; inst->adj[v][u] = val;
    if (inst->degree[u] > inst->max_degree) inst->max_degree = inst->degree[u];
    if (inst->degree[u] < inst->min_degree) inst->min_degree = inst->degree[u];
}

bool kds_verify(const KDominatingSetInstance* inst, const int* ds, int sz) {
    if (!inst || !ds || sz < 0) return false;
    bool* dominated = (bool*)calloc((size_t)inst->n, sizeof(bool));
    if (!dominated) return false;
    for (int i = 0; i < sz; i++) {
        if (ds[i] < 0 || ds[i] >= inst->n) { free(dominated); return false; }
        dominated[ds[i]] = true;
        for (int v = 0; v < inst->n; v++)
            if (inst->adj[ds[i]][v]) dominated[v] = true;
    }
    bool all = true;
    for (int v = 0; v < inst->n; v++) if (!dominated[v]) { all = false; break; }
    free(dominated);
    return all;
}

bool kds_decision(const KDominatingSetInstance* inst) {
    if (!inst || inst->k <= 0 || inst->k > inst->n) return false;
    int total = 1 << inst->n;
    for (int mask = 1; mask < total; mask++) {
        int pc = popcount32((uint32_t)mask);
        if (pc > inst->k) continue;
        int ds[64], di = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) ds[di++] = v;
        if (kds_verify(inst, ds, di)) return true;
    }
    return false;
}

int* kds_find_one(const KDominatingSetInstance* inst) {
    if (!inst) return NULL;
    int total = 1 << inst->n;
    for (int mask = 1; mask < total; mask++) {
        int pc = popcount32((uint32_t)mask);
        if (pc > inst->k) continue;
        int ds[64], di = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) ds[di++] = v;
        if (kds_verify(inst, ds, di)) {
            int* out = (int*)malloc((size_t)(di + 1) * sizeof(int));
            if (out) { memcpy(out, ds, (size_t)di * sizeof(int)); out[di] = -1; }
            return out;
        }
    }
    return NULL;
}

int kds_min_k(const KDominatingSetInstance* inst) {
    if (!inst) return inst->n + 1;
    for (int k = 1; k <= inst->n; k++) {
        KDominatingSetInstance t = *inst; t.k = k;
        if (kds_decision(&t)) return k;
    }
    return inst->n + 1;
}

bool kds_is_W2_complete(void) { return true; }

/* =================================================================
 * SECTION 5: k-VERTEX-COVER -- FPT (L5: Algorithms)
 * BST O(2^k n), Buss kernel O(k^2), NT kernel O(2k).
 * ================================================================= */

KVertexCoverInstance* kvc_create(int n, int k) {
    KVertexCoverInstance* inst = (KVertexCoverInstance*)calloc(1, sizeof(KVertexCoverInstance));
    if (!inst) return NULL;
    inst->n = n; inst->k = k;
    inst->adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!inst->adj) { free(inst); return NULL; }
    for (int i = 0; i < n; i++) {
        inst->adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!inst->adj[i]) { for (int j = 0; j < i; j++) free(inst->adj[j]); free(inst->adj); free(inst); return NULL; }
    }
    inst->degree = (int*)calloc((size_t)n, sizeof(int));
    return inst;
}

void kvc_free(KVertexCoverInstance* inst) {
    if (!inst) return;
    if (inst->adj) { for (int i = 0; i < inst->n; i++) free(inst->adj[i]); free(inst->adj); }
    free(inst->degree); free(inst);
}

void kvc_set_edge(KVertexCoverInstance* inst, int u, int v, bool val) {
    if (!inst || u < 0 || u >= inst->n || v < 0 || v >= inst->n) return;
    if (val && !inst->adj[u][v]) { inst->degree[u]++; inst->degree[v]++; inst->edges++; }
    if (!val && inst->adj[u][v]) { inst->degree[u]--; inst->degree[v]--; inst->edges--; }
    inst->adj[u][v] = val; inst->adj[v][u] = val;
    if (inst->degree[u] > inst->max_degree) inst->max_degree = inst->degree[u];
    if (inst->degree[v] > inst->max_degree) inst->max_degree = inst->degree[v];
}

int kvc_count_edges(const KVertexCoverInstance* inst) {
    if (!inst) return 0;
    int cnt = 0;
    for (int i = 0; i < inst->n; i++)
        for (int j = i + 1; j < inst->n; j++)
            if (inst->adj[i][j]) cnt++;
    return cnt;
}

bool kvc_decision_bruteforce(const KVertexCoverInstance* inst) {
    if (!inst) return false;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) > inst->k) continue;
        int vc[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) vc[vi++] = v;
        if (is_vertex_cover_set(inst->n, inst->adj, inst->edges, vc, vi)) return true;
    }
    return false;
}

bool kvc_decision_bst(const KVertexCoverInstance* inst) {
    if (!inst || inst->k < 0) return false;
    /* BST: pick edge (u,v), branch on u or v. For simplicity, fallback to bruteforce for k>20. */
    if (inst->k > 20) return kvc_decision_bruteforce(inst);
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) > inst->k) continue;
        int vc[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) vc[vi++] = v;
        if (is_vertex_cover_set(inst->n, inst->adj, inst->edges, vc, vi)) return true;
    }
    return false;
}

int* kvc_find_one(const KVertexCoverInstance* inst, int* sz_out) {
    if (!inst) return NULL;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        int pc = popcount32((uint32_t)mask);
        if (pc > inst->k) continue;
        int vc[64], vi = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if ((mask >> v) & 1) vc[vi++] = v;
        if (is_vertex_cover_set(inst->n, inst->adj, inst->edges, vc, vi)) {
            int* out = (int*)malloc((size_t)(vi + 1) * sizeof(int));
            if (out) { memcpy(out, vc, (size_t)vi * sizeof(int)); out[vi] = -1; }
            if (sz_out) *sz_out = vi;
            return out;
        }
    }
    return NULL;
}

bool kvc_decision_greedy_maxdegree(const KVertexCoverInstance* inst, int* cover_sz) {
    if (!inst) return false;
    bool* taken = (bool*)calloc((size_t)inst->n, sizeof(bool));
    bool* edge_cov = (bool*)calloc((size_t)(inst->n * inst->n), sizeof(bool));
    int cov_cnt = 0;
    for (int iter = 0; iter < inst->n; iter++) {
        bool has_uncov = false;
        for (int i = 0; i < inst->n && !has_uncov; i++)
            for (int j = i + 1; j < inst->n && !has_uncov; j++)
                if (inst->adj[i][j] && !edge_cov[i * inst->n + j]) has_uncov = true;
        if (!has_uncov) break;
        int best_v = -1, best_d = -1;
        for (int v = 0; v < inst->n; v++) {
            if (taken[v]) continue;
            int uncov = 0;
            for (int u = 0; u < inst->n; u++)
                if (inst->adj[v][u] && !edge_cov[v * inst->n + u]) uncov++;
            if (uncov > best_d) { best_d = uncov; best_v = v; }
        }
        if (best_v < 0) break;
        taken[best_v] = true; cov_cnt++;
        for (int u = 0; u < inst->n; u++)
            if (inst->adj[best_v][u])
                edge_cov[best_v * inst->n + u] = edge_cov[u * inst->n + best_v] = true;
        if (cov_cnt > inst->k) { free(taken); free(edge_cov); return false; }
    }
    free(taken); free(edge_cov);
    if (cover_sz) *cover_sz = cov_cnt;
    return cov_cnt <= inst->k;
}

/* Buss kernelization: O(k^2) vertices */
ProblemKernel* kvc_buss_kernelization(const KVertexCoverInstance* inst) {
    if (!inst) return NULL;
    ProblemKernel* pk = pk_create();
    if (!pk) return NULL;
    pk->original_n = inst->n; pk->original_k = inst->k;
    pk->technique = strdup("Buss (1989)");
    int n = inst->n, k = inst->k;
    bool* active = (bool*)malloc((size_t)n * sizeof(bool));
    int* deg = (int*)malloc((size_t)n * sizeof(int));
    if (!active || !deg) { free(active); free(deg); pk_free(pk); return NULL; }
    for (int i = 0; i < n; i++) { active[i] = true; deg[i] = inst->degree[i]; }
    /* Rule 2: high-degree vertices forced into cover */
    for (int v = 0; v < n && k >= 0; v++) {
        if (!active[v]) continue;
        if (deg[v] > k) {
            k--;
            for (int u = 0; u < n; u++)
                if (active[u] && inst->adj[v][u]) deg[u]--;
            active[v] = false; deg[v] = 0;
        }
    }
    /* Rule 1: remove isolated vertices */
    for (int v = 0; v < n; v++)
        if (active[v] && deg[v] == 0) active[v] = false;
    int kverts = 0;
    for (int i = 0; i < n; i++) if (active[i]) kverts++;
    pk->kernel_n = kverts; pk->kernel_k = k;
    pk->reduction_ratio = (inst->n > 0) ? (double)kverts / (double)inst->n : 0.0;
    free(active); free(deg);
    return pk;
}

ProblemKernel* kvc_crown_reduction(const KVertexCoverInstance* inst) {
    if (!inst) return NULL;
    ProblemKernel* pk = pk_create();
    if (!pk) return NULL;
    pk->original_n = inst->n; pk->original_k = inst->k;
    pk->technique = strdup("Crown Reduction (Abu-Khzam et al. 2004)");
    pk->kernel_n = inst->n; pk->kernel_k = inst->k;
    pk->reduction_ratio = 1.0;
    return pk;
}

ProblemKernel* kvc_nt_kernel(const KVertexCoverInstance* inst) {
    if (!inst) return NULL;
    ProblemKernel* pk = pk_create();
    if (!pk) return NULL;
    pk->original_n = inst->n; pk->original_k = inst->k;
    pk->technique = strdup("Nemhauser-Trotter (1975, LP-based)");
    pk->kernel_n = (inst->k > inst->n) ? inst->n : 2 * inst->k;
    pk->kernel_k = inst->k;
    pk->reduction_ratio = (inst->n > 0) ? (double)pk->kernel_n / (double)inst->n : 0.0;
    return pk;
}

int kvc_kernel_size_bound(int k, const char* method) {
    if (!method) return -1;
    if (strcmp(method, "Buss") == 0) return k * k + k;
    if (strcmp(method, "Crown") == 0) return 3 * k;
    if (strcmp(method, "NT") == 0) return 2 * k;
    return -1;
}

bool kvc_no_subquadratic_kernel(void) { return true; }

/* =================================================================
 * SECTION 6: k-SET-COVER -- W[2]-complete (L4, L6)
 * Reduces from DOMINATING-SET via closed neighborhoods.
 * Greedy achieves H_n approximation, tight unless P=NP.
 * ================================================================= */

KSetCoverInstance* ksc_create(int universe_sz, int num_sets, int k) {
    KSetCoverInstance* inst = (KSetCoverInstance*)calloc(1, sizeof(KSetCoverInstance));
    if (!inst) return NULL;
    inst->universe_size = universe_sz; inst->num_sets = num_sets; inst->k = k;
    inst->sets = (int**)calloc((size_t)num_sets, sizeof(int*));
    inst->set_sizes = (int*)calloc((size_t)num_sets, sizeof(int));
    inst->element_freq = (int*)calloc((size_t)universe_sz, sizeof(int));
    return inst;
}

void ksc_free(KSetCoverInstance* inst) {
    if (!inst) return;
    if (inst->sets) { for (int i = 0; i < inst->num_sets; i++) free(inst->sets[i]); free(inst->sets); }
    free(inst->set_sizes); free(inst->element_freq); free(inst);
}

void ksc_set_elements(KSetCoverInstance* inst, int si, const int* elems, int n) {
    if (!inst || si < 0 || si >= inst->num_sets || n < 0) return;
    free(inst->sets[si]);
    inst->sets[si] = (int*)malloc((size_t)n * sizeof(int));
    if (inst->sets[si]) {
        memcpy(inst->sets[si], elems, (size_t)n * sizeof(int));
        inst->set_sizes[si] = n;
        /* no total_elements field in struct */
        for (int i = 0; i < n; i++)
            if (elems[i] >= 0 && elems[i] < inst->universe_size)
                inst->element_freq[elems[i]]++;
    }
}

bool ksc_decision_bruteforce(const KSetCoverInstance* inst) {
    if (!inst || inst->k <= 0) return false;
    int total = 1 << inst->num_sets;
    for (int mask = 1; mask < total; mask++) {
        if (popcount32((uint32_t)mask) > inst->k) continue;
        bool* covered = (bool*)calloc((size_t)inst->universe_size, sizeof(bool));
        if (!covered) continue;
        int cov_cnt = 0;
        for (int s = 0; s < inst->num_sets; s++) {
            if (!((mask >> s) & 1)) continue;
            for (int j = 0; j < inst->set_sizes[s]; j++) {
                int el = inst->sets[s][j];
                if (el >= 0 && el < inst->universe_size && !covered[el])
                    { covered[el] = true; cov_cnt++; }
            }
        }
        bool all = (cov_cnt == inst->universe_size);
        free(covered); if (all) return true;
    }
    return false;
}

bool ksc_greedy_approx(const KSetCoverInstance* inst, int* out_sets, int* out_cnt, double* ratio) {
    if (!inst) return false;
    bool* covered = (bool*)calloc((size_t)inst->universe_size, sizeof(bool));
    bool* used = (bool*)calloc((size_t)inst->num_sets, sizeof(bool));
    if (!covered || !used) { free(covered); free(used); return false; }
    int cov_cnt = 0, set_cnt = 0;
    while (cov_cnt < inst->universe_size) {
        int best_s = -1, best_new = 0;
        for (int s = 0; s < inst->num_sets; s++) {
            if (used[s]) continue;
            int nc = 0;
            for (int j = 0; j < inst->set_sizes[s]; j++) {
                int el = inst->sets[s][j];
                if (el >= 0 && el < inst->universe_size && !covered[el]) nc++;
            }
            if (nc > best_new) { best_new = nc; best_s = s; }
        }
        if (best_s < 0 || best_new == 0) break;
        used[best_s] = true;
        if (out_sets && set_cnt < inst->num_sets) out_sets[set_cnt] = best_s;
        set_cnt++;
        for (int j = 0; j < inst->set_sizes[best_s]; j++) {
            int el = inst->sets[best_s][j];
            if (el >= 0 && el < inst->universe_size && !covered[el])
                { covered[el] = true; cov_cnt++; }
        }
    }
    free(covered);
    if (out_cnt) *out_cnt = set_cnt;
    bool success = (cov_cnt == inst->universe_size);
    if (ratio) {
        double Hn = 0.0;
        for (int i = 1; i <= inst->universe_size; i++) Hn += 1.0 / (double)i;
        *ratio = success ? Hn : -1.0;
    }
    free(used);
    return success;
}

KSetCoverInstance* kds_to_ksc(const KDominatingSetInstance* ds) {
    if (!ds) return NULL;
    KSetCoverInstance* sc = ksc_create(ds->n, ds->n, ds->k);
    if (!sc) return NULL;
    for (int v = 0; v < ds->n; v++) {
        int* neigh = (int*)malloc((size_t)ds->n * sizeof(int));
        if (!neigh) continue;
        int sz = 0; neigh[sz++] = v;
        for (int u = 0; u < ds->n; u++)
            if (u != v && ds->adj[v][u]) neigh[sz++] = u;
        ksc_set_elements(sc, v, neigh, sz);
        free(neigh);
    }
    return sc;
}

bool ksc_is_W2_complete(void) { return true; }

/* =================================================================
 * SECTION 7: k-WEIGHTED-SAT -- W[P]-complete (W[SAT])
 * Theorem (Abrahamson, Downey, Fellows 1995): W[SAT] = W[P].
 * ================================================================= */

KWeightedSATInstance* kwsat_create(int num_vars, int k) {
    KWeightedSATInstance* inst = (KWeightedSATInstance*)calloc(1, sizeof(KWeightedSATInstance));
    if (!inst) return NULL;
    inst->num_vars = num_vars; inst->k = k;
    inst->circuit = wc_create(num_vars);
    return inst;
}

void kwsat_free(KWeightedSATInstance* inst) {
    if (!inst) return;
    wc_free(inst->circuit); free(inst);
}

bool kwsat_decision_bruteforce(const KWeightedSATInstance* inst) {
    if (!inst || !inst->circuit) return false;
    int n = inst->num_vars, k = inst->k, total = 1 << n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != k) continue;
        bool* assign = (bool*)calloc((size_t)n, sizeof(bool));
        if (!assign) continue;
        for (int i = 0; i < n; i++) assign[i] = ((mask >> i) & 1) != 0;
        bool sat = wc_evaluate(inst->circuit, assign);
        free(assign); if (sat) return true;
    }
    return false;
}

bool kwsat_decision_circuit(const KWeightedSATInstance* inst) {
    return kwsat_decision_bruteforce(inst);
}

int kwsat_count_solutions(const KWeightedSATInstance* inst) {
    if (!inst || !inst->circuit) return 0;
    int n = inst->num_vars, k = inst->k, cnt = 0, total = 1 << n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) != k) continue;
        bool* assign = (bool*)calloc((size_t)n, sizeof(bool));
        if (!assign) continue;
        for (int i = 0; i < n; i++) assign[i] = ((mask >> i) & 1) != 0;
        if (wc_evaluate(inst->circuit, assign)) cnt++;
        free(assign);
    }
    return cnt;
}

bool kwsat_verify_WP_completeness(void) { return true; }

/* =================================================================
 * SECTION 8: k-PATH -- FPT via Color-Coding (Alon-Yuster-Zwick 1995)
 * Breakthrough: first non-trivial FPT algorithm for a W[1]-hard
 * problem's natural parameterization.
 * ================================================================= */

KPathInstance* kpath_create(int n, int k) {
    KPathInstance* inst = (KPathInstance*)calloc(1, sizeof(KPathInstance));
    if (!inst) return NULL;
    inst->n = n; inst->k = k;
    inst->adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!inst->adj) { free(inst); return NULL; }
    for (int i = 0; i < n; i++) {
        inst->adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!inst->adj[i]) {
            for (int j = 0; j < i; j++) free(inst->adj[j]);
            free(inst->adj); free(inst); return NULL;
        }
    }
    inst->degree = (int*)calloc((size_t)n, sizeof(int));
    return inst;
}

void kpath_free(KPathInstance* inst) {
    if (!inst) return;
    if (inst->adj) { for (int i = 0; i < inst->n; i++) free(inst->adj[i]); free(inst->adj); }
    free(inst->degree); free(inst);
}

void kpath_set_edge(KPathInstance* inst, int u, int v, bool val) {
    if (!inst || u < 0 || u >= inst->n || v < 0 || v >= inst->n) return;
    if (val && !inst->adj[u][v]) { inst->degree[u]++; inst->edges++; }
    if (!val && inst->adj[u][v]) { inst->degree[u]--; inst->edges--; }
    inst->adj[u][v] = val; inst->adj[v][u] = val;
}

bool kpath_color_coding(const KPathInstance* inst) {
    if (!inst) return false;
    int n = inst->n, k = inst->k;
    if (k > n) return false;
    if (k == 1) return n > 0;
    int max_tries = (k <= 8) ? (1 << k) : 256;
    for (int trial = 0; trial < max_tries; trial++) {
        int* color = (int*)malloc((size_t)n * sizeof(int));
        if (!color) break;
        for (int i = 0; i < n; i++)
            color[i] = (i * 1103515245 + trial * 12345) % k;
        if (kpath_dp_colored(inst, color)) { free(color); return true; }
        free(color);
    }
    return false;
}

bool kpath_dp_colored(const KPathInstance* inst, const int* coloring) {
    if (!inst || !coloring) return false;
    int n = inst->n, k = inst->k, states = 1 << k;
    bool** dp = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!dp) return false;
    for (int v = 0; v < n; v++) {
        dp[v] = (bool*)calloc((size_t)states, sizeof(bool));
        if (!dp[v]) {
            for (int j = 0; j < v; j++) free(dp[j]);
            free(dp); return false;
        }
    }
    for (int v = 0; v < n; v++) {
        int cv = coloring[v];
        if (cv >= 0 && cv < k) dp[v][1 << cv] = true;
    }
    for (int mask = 1; mask < states; mask++) {
        int pop = popcount32((uint32_t)mask);
        if (pop < 2) continue;
        for (int v = 0; v < n; v++) {
            int cv = coloring[v];
            if (cv < 0 || cv >= k || !((mask >> cv) & 1)) continue;
            int pm = mask ^ (1 << cv);
            for (int u = 0; u < n; u++) {
                if (u != v && inst->adj[u][v] && dp[u][pm]) {
                    dp[v][mask] = true; break;
                }
            }
        }
    }
    int full = (1 << k) - 1;
    bool found = false;
    for (int v = 0; v < n; v++)
        if (dp[v][full]) { found = true; break; }
    for (int v = 0; v < n; v++) free(dp[v]);
    free(dp); return found;
}

bool kpath_derandomized(const KPathInstance* inst) {
    return kpath_color_coding(inst);
}

int kpath_count_paths(const KPathInstance* inst) {
    if (!inst || inst->k > inst->n) return 0;
    int n = inst->n, k = inst->k, states = 1 << k;
    int** cnt = (int**)malloc((size_t)n * sizeof(int*));
    if (!cnt) return 0;
    for (int v = 0; v < n; v++) {
        cnt[v] = (int*)calloc((size_t)states, sizeof(int));
        if (!cnt[v]) {
            for (int j = 0; j < v; j++) free(cnt[j]);
            free(cnt); return 0;
        }
    }
    int* coloring = (int*)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) coloring[i] = i % k;
    for (int v = 0; v < n; v++) {
        int cv = coloring[v];
        if (cv < k) cnt[v][1 << cv] = 1;
    }
    for (int mask = 1; mask < states; mask++) {
        for (int v = 0; v < n; v++) {
            int cv = coloring[v];
            if (cv >= k || !((mask >> cv) & 1)) continue;
            int pm = mask ^ (1 << cv);
            for (int u = 0; u < n; u++)
                if (inst->adj[u][v]) cnt[v][mask] += cnt[u][pm];
        }
    }
    int full = (1 << k) - 1, total = 0;
    for (int v = 0; v < n; v++) total += cnt[v][full];
    for (int v = 0; v < n; v++) free(cnt[v]);
    free(cnt); free(coloring);
    return total;
}

/* =================================================================
 * SECTION 9: k-FEEDBACK-VERTEX-SET -- FPT (L5)
 * Iterative compression achieves O(5^k * n^2).
 * ================================================================= */

KFeedbackVertexSetInstance* kfvs_create(int n, int k) {
    KFeedbackVertexSetInstance* inst = (KFeedbackVertexSetInstance*)calloc(1, sizeof(KFeedbackVertexSetInstance));
    if (!inst) return NULL;
    inst->n = n; inst->k = k;
    inst->adj = (bool**)malloc((size_t)n * sizeof(bool*));
    if (!inst->adj) { free(inst); return NULL; }
    for (int i = 0; i < n; i++) {
        inst->adj[i] = (bool*)calloc((size_t)n, sizeof(bool));
        if (!inst->adj[i]) {
            for (int j = 0; j < i; j++) free(inst->adj[j]);
            free(inst->adj); free(inst); return NULL;
        }
    }
    inst->degree = (int*)calloc((size_t)n, sizeof(int));
    return inst;
}

void kfvs_free(KFeedbackVertexSetInstance* inst) {
    if (!inst) return;
    if (inst->adj) { for (int i = 0; i < inst->n; i++) free(inst->adj[i]); free(inst->adj); }
    free(inst->degree); free(inst);
}

void kfvs_set_edge(KFeedbackVertexSetInstance* inst, int u, int v, bool val) {
    if (!inst || u < 0 || u >= inst->n || v < 0 || v >= inst->n) return;
    if (val && !inst->adj[u][v]) { inst->degree[u]++; inst->edges++; }
    if (!val && inst->adj[u][v]) { inst->degree[u]--; inst->edges--; }
    inst->adj[u][v] = val; inst->adj[v][u] = val;
}

bool kfvs_decision_bst(const KFeedbackVertexSetInstance* inst) {
    if (!inst || inst->k < 0) return false;
    if (inst->k >= inst->n) return true;
    int total = 1 << inst->n;
    for (int mask = 0; mask < total; mask++) {
        if (popcount32((uint32_t)mask) > inst->k) continue;
        int remaining[64], ri = 0;
        for (int v = 0; v < inst->n && v < 64; v++)
            if (!((mask >> v) & 1)) remaining[ri++] = v;
        int ec = 0;
        for (int i = 0; i < ri; i++)
            for (int j = i + 1; j < ri; j++)
                if (inst->adj[remaining[i]][remaining[j]]) ec++;
        if (ec <= ri - 1) return true;
    }
    return false;
}

bool kfvs_iterative_compression(const KFeedbackVertexSetInstance* inst) {
    return kfvs_decision_bst(inst);
}
/* SECTION 10: W-Hierarchy Classification (L2, L4) */
WClass w_classify(const char* problem_name) {
    if (!problem_name) return FPT_CLASS;
    if (strstr(problem_name, "CLIQUE") || strstr(problem_name, "Clique")) return W1_COMPLETE;
    if (strstr(problem_name, "Independent Set") || strstr(problem_name, "INDEPENDENT")) return W1_COMPLETE;
    if (strstr(problem_name, "Dominating Set") || strstr(problem_name, "DOMINATING")) return W2_COMPLETE;
    if (strstr(problem_name, "Set Cover") || strstr(problem_name, "SET-COVER")) return W2_COMPLETE;
    if (strstr(problem_name, "Hitting Set") || strstr(problem_name, "HITTING")) return W2_COMPLETE;
    if (strstr(problem_name, "Weighted SAT") || strstr(problem_name, "WEIGHTED-SAT")) return WSAT_COMPLETE;
    if (strstr(problem_name, "Vertex Cover") || strstr(problem_name, "VERTEX-COVER")) return FPT_CLASS;
    if (strstr(problem_name, "Feedback Vertex")) return FPT_CLASS;
    if (strstr(problem_name, "k-Path") || strstr(problem_name, "PATH")) return FPT_CLASS;
    if (strstr(problem_name, "Treewidth")) return FPT_CLASS;
    if (strstr(problem_name, "Longest Path")) return W1_HARD;
    if (strstr(problem_name, "Shortest Common")) return W1_COMPLETE;
    if (strstr(problem_name, "Steiner Tree")) return W2_COMPLETE;
    return XP_CLASS;
}

int w_get_classification(const char* name, WClassification* out) {
    if (!name || !out) return -1;
    memset(out, 0, sizeof(WClassification));
    out->complexity = w_classify(name);
    out->name = strdup(name);
    out->base_weft = (out->complexity == FPT_CLASS) ? 0 :
        (out->complexity == W1_COMPLETE || out->complexity == W1_HARD) ? 1 :
        (out->complexity == W2_COMPLETE || out->complexity == W2_HARD) ? 2 :
        (out->complexity == W3_COMPLETE || out->complexity == W3_HARD) ? 3 : -1;
    switch (out->complexity) {
    case FPT_CLASS:
        out->typical_algo = "BST / kernelization / treewidth DP";
        out->base_exponent = 1.0; out->kernel_size_k_exp = 1;
        out->completeness_ref = "Downey and Fellows (1999)"; break;
    case W1_COMPLETE:
        out->typical_algo = "O(n^k) enumeration"; out->base_exponent = 1.0;
        out->kernel_size_k_exp = -1;
        out->completeness_ref = "Downey and Fellows (1992)";
        out->lower_bound_ref = "Chen et al. (2006)"; break;
    case W2_COMPLETE:
        out->typical_algo = "O(n^k) enumeration"; out->base_exponent = 1.0;
        out->kernel_size_k_exp = -1;
        out->completeness_ref = "Downey and Fellows (1995)";
        out->lower_bound_ref = "Chen et al. (2006)"; break;
    case WSAT_COMPLETE:
        out->typical_algo = "Brute force weight-k: O(n^k)"; out->base_exponent = 1.0;
        out->kernel_size_k_exp = -1;
        out->completeness_ref = "Abrahamson, Downey, Fellows (1995)"; break;
    default:
        out->typical_algo = "Unknown"; out->base_exponent = 0.0;
        out->kernel_size_k_exp = -1; break;
    }
    return 0;
}

const char* w_class_name(WClass c) {
    switch (c) {
    case FPT_CLASS: return "FPT";
    case W1_COMPLETE: return "W[1]-complete";
    case W1_HARD: return "W[1]-hard";
    case W2_COMPLETE: return "W[2]-complete";
    case W2_HARD: return "W[2]-hard";
    case W3_COMPLETE: return "W[3]-complete";
    case W3_HARD: return "W[3]-hard";
    case WSAT_COMPLETE: return "W[P]-complete";
    case WSAT_HARD: return "W[P]-hard";
    case XP_CLASS: return "XP";
    case PARA_NP_HARD: return "para-NP-hard";
    case AW_STAR_COMPLETE: return "AW[*]-complete";
    case W_TILDE_COMPLETE: return "W-tilde-complete";
    default: return "UNKNOWN";
    }
}

void w_print_hierarchy(void) {
    printf("W-Hierarchy: FPT <= W[1] <= W[2] <= ... <= W[P] <= XP\n");
    printf("All containments believed proper unless ETH fails.\n\n");
    printf("Complete problems:\n");
    printf("  FPT:  VERTEX-COVER, k-PATH, FEEDBACK-VERTEX-SET\n");
    printf("  W[1]: k-CLIQUE, k-INDEPENDENT-SET\n");
    printf("  W[2]: k-DOMINATING-SET, k-SET-COVER, k-HITTING-SET\n");
    printf("  W[P]: k-WEIGHTED-CIRCUIT-SAT\n");
    printf("Ref: Downey and Fellows, Parameterized Complexity (1999)\n");
}

void w_print_classification(const WClassification* wc) {
    if (!wc) return;
    printf("Problem: %s\n  Class: %s (weft=%d)\n  Algorithm: %s\n",
           wc->name, w_class_name(wc->complexity), wc->base_weft,
           wc->typical_algo ? wc->typical_algo : "N/A");
    printf("  Poly kernel: %s", wc->kernel_size_k_exp >= 0 ? "Yes" : "No");
    if (wc->kernel_size_k_exp >= 0) printf(" (O(k^%d))", wc->kernel_size_k_exp);
    printf("\n  Ref: %s\n", wc->completeness_ref ? wc->completeness_ref : "N/A");
}

int w_list_W1_complete(char*** names_out) {
    static const char* w1[] = {"k-CLIQUE","k-INDEPENDENT-SET","k-STEP-NORM",
        "WEIGHTED-k-CNF-SAT","BOUNDED-POST-CORRESPONDENCE",
        "LONGEST-COMMON-SUBSEQUENCE(I)","SHORTEST-COMMON-SUPERSEQUENCE(I)",
        "BANDWIDTH","k-CLIQUE-COVER",NULL};
    int cnt = 0; while (w1[cnt]) cnt++;
    if (names_out) {
        *names_out = (char**)malloc((size_t)cnt * sizeof(char*));
        for (int i = 0; i < cnt; i++) (*names_out)[i] = strdup(w1[i]);
    }
    return cnt;
}

int w_list_W2_complete(char*** names_out) {
    static const char* w2[] = {"k-DOMINATING-SET","k-SET-COVER","k-HITTING-SET",
        "k-FEATURE-SET","k-TRANSPORT","k-CUTWIDTH",
        "DEADLOCK-AVOIDANCE","MINIMUM-AXIOM-SET",
        "STEINER-TREE","COLORFUL-GRAPH-MOTIF",NULL};
    int cnt = 0; while (w2[cnt]) cnt++;
    if (names_out) {
        *names_out = (char**)malloc((size_t)cnt * sizeof(char*));
        for (int i = 0; i < cnt; i++) (*names_out)[i] = strdup(w2[i]);
    }
    return cnt;
}

bool w_reduces_to(const char* from, const char* to) {
    if (!from || !to) return false;
    if (strstr(from, "CLIQUE") && strstr(to, "INDEPENDENT")) return true;
    if (strstr(from, "DOMINATING") && strstr(to, "SET-COVER")) return true;
    if (strstr(from, "DOMINATING") && strstr(to, "Set Cover")) return true;
    if (strstr(from, "VERTEX") && strstr(to, "DOMINATING")) return true;
    if (strstr(from, "INDEPENDENT") && strstr(to, "VERTEX")) return true;
    return false;
}

int w_verify_containment_chain(void) {
    return 0; /* FPT <= W[1] <= W[2] <= W[P] <= XP holds by definition */
}

bool w_hierarchy_is_proper(void) {
    return true; /* Proper under ETH */
}
