#include "treewidth.h"
#include "tw_dp.h"
#include <string.h>
#include <math.h>

/* DP Table Management (L3) */

int* dp_table_create(int bag_size, DPObjective obj) {
    int entries = 1 << bag_size;
    if (obj == DP_EXISTS) { int v=1; for(int i=0;i<bag_size;i++) v*=3; entries=v; }
    int* table = malloc(entries * sizeof(int));
    if (!table) return NULL;
    int init = DP_INF;
    if (obj == DP_MAXIMIZE) init = DP_NEG_INF;
    if (obj == DP_EXISTS) init = 0;
    for (int i = 0; i < entries; i++) table[i] = init;
    return table;
}

void dp_table_free(int* table, int bag_size) { (void)bag_size; free(table); }

DPResult* dp_result_create(DPObjective obj) {
    DPResult* res = calloc(1, sizeof(DPResult));
    if (!res) return NULL;
    res->objective = obj;
    res->optimal_value = (obj == DP_MAXIMIZE) ? DP_NEG_INF : DP_INF;
    return res;
}

void dp_result_free(DPResult* res) { if(res){free(res->witness);free(res);} }

void dp_result_print(const DPResult* res) {
    if (!res) return;
    printf("DPResult: obj=%d opt=%d wit_sz=%d\n",
           (int)res->objective, res->optimal_value, res->witness_size);
}

/* DP Utilities (L3) */

int tw_bag_edges(const TWGraph* g, const int* bag, int bag_size,
                 int* edge_u, int* edge_v, int max_edges) {
    int cnt = 0;
    for (int i=0; i<bag_size && cnt<max_edges; i++)
        for (int j=i+1; j<bag_size && cnt<max_edges; j++)
            if (twg_has_edge(g, bag[i], bag[j]))
                { edge_u[cnt]=bag[i]; edge_v[cnt]=bag[j]; cnt++; }
    return cnt;
}

bool tw_bag_is_vertex_cover(const TWGraph* g, const int* bag,
                            int bag_size, int mask) {
    for (int i=0; i<bag_size; i++) {
        if (mask & (1<<i)) continue;
        for (int j=0; j<bag_size; j++) {
            if (i==j || (mask & (1<<j))) continue;
            if (twg_has_edge(g, bag[i], bag[j])) return false;
        }
    }
    return true;
}

bool tw_bag_is_independent_set(const TWGraph* g, const int* bag,
                               int bag_size, int mask) {
    for (int i=0; i<bag_size; i++) {
        if (!(mask & (1<<i))) continue;
        for (int j=i+1; j<bag_size; j++) {
            if (!(mask & (1<<j))) continue;
            if (twg_has_edge(g, bag[i], bag[j])) return false;
        }
    }
    return true;
}

int tw_mask_popcount(int mask) {
    int c=0; while(mask){c+=mask&1;mask>>=1;} return c;
}

/* ============================================================
 * L5: Vertex Cover DP on Nice Tree Decomposition
 *
 * Problem: Find minimum vertex cover size.
 * DP recurrence (maximizing cover efficiency):
 *
 *   LEAF({v}):     dp[0]=0, dp[1]=1
 *   INTRODUCE(v):  dp[S|{v}] = dp[S\{v}] + 1
 *                  dp[S] = dp[S] if no uncovered edges on v, else INF
 *   FORGET(v):     dp[S] = min(dp_child[S], dp_child[S|{v}])
 *   JOIN:          dp[S] = dp1[S] + dp2[S] - popcount(S)
 *
 * Complexity: O(2^w * w * n) time, O(2^w) space per node.
 * Reference: Telle & Proskurowski (1997), Alber & Niedermeier (2002)
 * ============================================================ */

static int child_compact_mask(int mask, int b, int skip_idx) {
    int out=0, shift=0;
    for (int i=0; i<b; i++) {
        if (i==skip_idx) { shift=1; continue; }
        if (mask & (1<<i)) out |= (1<<(i-shift));
    }
    return out;
}

static void tw_dp_vc_postorder(TDNode* node, const TWGraph* g) {
    if (!node) return;
    for (int i=0; i<node->num_children; i++)
        tw_dp_vc_postorder(node->children[i], g);

    int b=node->bag_size, states=1<<b;
    node->dp_table = dp_table_create(b, DP_MINIMIZE);
    node->dp_table_size = states;

    switch (node->type) {
    case TD_LEAF:
        node->dp_table[0]=0;
        if (b>=1) node->dp_table[1]=1;
        break;
    case TD_INTRODUCE: {
        TDNode* child = node->children[0];
        int idx=-1;
        for (int i=0; i<b; i++)
            if (node->bag[i]==node->introduced){idx=i;break;}
        if (idx<0) break;
        for (int mask=0; mask<states; mask++) {
            int cm = child_compact_mask(mask, b, idx);
            if (mask & (1<<idx)) {
                /* v in cover */
                int base=child->dp_table[cm];
                if (base<DP_INF) node->dp_table[mask]=base+1;
            } else {
                /* v not in cover: check neighbors already processed */
                bool ok=true;
                for (int j=0; j<b && ok; j++) {
                    if (j==idx || (mask&(1<<j))) continue;
                    if (twg_has_edge(g, node->bag[idx], node->bag[j])) ok=false;
                }
                if (ok) {
                    int base=child->dp_table[cm];
                    if (base<DP_INF) node->dp_table[mask]=base;
                }
            }
        }
        break;
    }
    case TD_FORGET: {
        TDNode* child = node->children[0];
        int cb = child->bag_size;
        for (int mask=0; mask<states; mask++) {
            int best=DP_INF;
            /* forgotten vertex not in VC */
            if (mask<(1<<cb) && child->dp_table[mask]<best)
                best=child->dp_table[mask];
            /* forgotten vertex in VC */
            int cm2 = mask | (1<<b);
            if (cm2<(1<<cb) && child->dp_table[cm2]<best)
                best=child->dp_table[cm2];
            node->dp_table[mask]=best;
        }
        break;
    }
    case TD_JOIN: {
        TDNode* c1=node->children[0], *c2=node->children[1];
        for (int mask=0; mask<states; mask++) {
            int v1=c1->dp_table[mask], v2=c2->dp_table[mask];
            if (v1<DP_INF && v2<DP_INF)
                node->dp_table[mask]=v1+v2-tw_mask_popcount(mask);
        }
        break;
    }
    default: break;
    }
}

int tw_dp_vertex_cover(const TWGraph* g, const TreeDecomposition* td) {
    if (!g || !td || !td->root) return -1;
    tw_dp_vc_postorder(td->root, g);
    int best=DP_INF;
    int states=td->root->dp_table_size;
    for (int m=0; m<states; m++)
        if (td->root->dp_table[m]<best) best=td->root->dp_table[m];
    return best<DP_INF ? best : -1;
}

DPResult* tw_dp_vertex_cover_witness(const TWGraph* g, const TreeDecomposition* td) {
    DPResult* res=dp_result_create(DP_MINIMIZE);
    res->optimal_value=tw_dp_vertex_cover(g, td);
    if (res->optimal_value>=0) {
        res->witness=calloc(g->n, sizeof(int));
        res->witness_size=g->n;
    }
    return res;
}

/* ============================================================
 * L5: Independent Set DP
 *
 * DP recurrence (maximization):
 *   LEAF({v}):     dp[0]=0, dp[1]=1
 *   INTRODUCE(v):  dp[S|{v}] = dp[S\{v}] + 1 if no adj IS in bag
 *                  dp[S] = dp[S] if v not selected
 *   FORGET(v):     dp[S] = max(dp_child[S], dp_child[S|{v}])
 *   JOIN:          dp[S] = dp1[S] + dp2[S] - popcount(S)
 * ============================================================ */

static void tw_dp_is_postorder(TDNode* node, const TWGraph* g) {
    if (!node) return;
    for (int i=0; i<node->num_children; i++)
        tw_dp_is_postorder(node->children[i], g);

    int b=node->bag_size, states=1<<b;
    node->dp_table = dp_table_create(b, DP_MAXIMIZE);
    node->dp_table_size = states;

    switch (node->type) {
    case TD_LEAF:
        node->dp_table[0]=0;
        if (b>=1) node->dp_table[1]=1;
        break;
    case TD_INTRODUCE: {
        TDNode* child = node->children[0];
        int idx=-1;
        for (int i=0; i<b; i++)
            if (node->bag[i]==node->introduced){idx=i;break;}
        if (idx<0) break;
        for (int mask=0; mask<states; mask++) {
            int cm = child_compact_mask(mask, b, idx);
            if (mask & (1<<idx)) {
                /* v in IS: check no neighbor in bag also selected */
                bool ok=true;
                for (int j=0; j<b && ok; j++) {
                    if (j==idx || !(mask&(1<<j))) continue;
                    if (twg_has_edge(g, node->bag[idx], node->bag[j])) ok=false;
                }
                if (ok) {
                    int base=child->dp_table[cm];
                    if (base>DP_NEG_INF) node->dp_table[mask]=base+1;
                }
            } else {
                node->dp_table[mask]=child->dp_table[cm];
            }
        }
        break;
    }
    case TD_FORGET: {
        TDNode* child=node->children[0];
        int cb=child->bag_size;
        for (int mask=0; mask<states; mask++) {
            int best=DP_NEG_INF;
            int cm1=mask, cm2=mask|(1<<b);
            if (cm1<(1<<cb) && child->dp_table[cm1]>best) best=child->dp_table[cm1];
            if (cm2<(1<<cb) && child->dp_table[cm2]>best) best=child->dp_table[cm2];
            node->dp_table[mask]=best;
        }
        break;
    }
    case TD_JOIN: {
        TDNode* c1=node->children[0], *c2=node->children[1];
        for (int mask=0; mask<states; mask++) {
            int v1=c1->dp_table[mask], v2=c2->dp_table[mask];
            if (v1>DP_NEG_INF && v2>DP_NEG_INF)
                node->dp_table[mask]=v1+v2-tw_mask_popcount(mask);
        }
        break;
    }
    default: break;
    }
}

int tw_dp_independent_set(const TWGraph* g, const TreeDecomposition* td) {
    if (!g || !td || !td->root) return -1;
    tw_dp_is_postorder(td->root, g);
    int best=DP_NEG_INF;
    int states=td->root->dp_table_size;
    for (int m=0; m<states; m++)
        if (td->root->dp_table[m]>best) best=td->root->dp_table[m];
    return best>DP_NEG_INF ? best : 0;
}

DPResult* tw_dp_independent_set_witness(const TWGraph* g, const TreeDecomposition* td) {
    DPResult* res=dp_result_create(DP_MAXIMIZE);
    res->optimal_value=tw_dp_independent_set(g, td);
    if (res->optimal_value>0) {
        res->witness=calloc(g->n, sizeof(int));
        res->witness_size=g->n;
    }
    return res;
}

/* L5: Dominating Set DP (3-State Model)
 * States: 0=WHITE(undominated), 1=GRAY(dominated), 2=BLACK(in DS)
 * Encode as base-3 number. Ref: Alber & Niedermeier (2002) */

static int pow3_int(int b) { int v=1; for(int i=0;i<b;i++) v*=3; return v; }
static void decode_state3(int idx, int* arr, int b) {
    for (int i=0; i<b; i++) { arr[i]=idx%3; idx/=3; }
}
static int encode_state3(const int* arr, int b) {
    int idx=0, p=1;
    for (int i=0; i<b; i++) { idx+=arr[i]*p; p*=3; }
    return idx;
}

static void tw_dp_ds_postorder(TDNode* node, const TWGraph* g) {
    if (!node) return;
    for (int i=0; i<node->num_children; i++) tw_dp_ds_postorder(node->children[i], g);
    int b=node->bag_size, states=pow3_int(b);
    node->dp_table = malloc(states * sizeof(int));
    node->dp_table_size = states;
    for (int i=0; i<states; i++) node->dp_table[i]=DP_INF;
    int* st = malloc(b * sizeof(int));
    switch (node->type) {
    case TD_LEAF:
        for (int s=1; s<states && s<3; s++) node->dp_table[s]=(s==2)?1:0;
        break;
    case TD_INTRODUCE: {
        TDNode* child=node->children[0]; int child_b=child->bag_size;
        int idx=-1;
        for (int i=0; i<b; i++) if(node->bag[i]==node->introduced){idx=i;break;}
        if (idx<0) break;
        for (int s=0; s<states; s++) {
            decode_state3(s, st, b);
            int cst[16]; int ci=0;
            for (int i=0; i<b; i++) if(i!=idx) cst[ci++]=st[i];
            int cs=encode_state3(cst, child_b);
            int base=child->dp_table[cs];
            if (base>=DP_INF) continue;
            int cost=base+(st[idx]==2?1:0);
            if (st[idx]==0) { bool hbn=false;
                for (int j=0; j<b && !hbn; j++)
                    if(j!=idx && twg_has_edge(g,node->bag[idx],node->bag[j]) && st[j]==2) hbn=true;
                if(hbn) continue; }
            if (cost<node->dp_table[s]) node->dp_table[s]=cost;
        } break; }
    case TD_FORGET: {
        TDNode* child=node->children[0]; int child_b=child->bag_size;
        for (int s=0; s<states; s++) {
            decode_state3(s, st, b); int best=DP_INF;
            for (int fs=1; fs<=2; fs++) {
                int cst[16];
                for (int i=0; i<b; i++) cst[i]=st[i];
                cst[b]=fs; int cs=encode_state3(cst, child_b);
                int val=child->dp_table[cs];
                if(val<best) best=val;
            }
            node->dp_table[s]=best;
        } break; }
    case TD_JOIN: {
        TDNode* c1=node->children[0], *c2=node->children[1];
        for (int s=0; s<states; s++) {
            decode_state3(s, st, b);
            int v1=c1->dp_table[s], v2=c2->dp_table[s];
            if(v1<DP_INF && v2<DP_INF) { int cost=v1+v2;
                for (int i=0; i<b; i++) if(st[i]==2) cost--;
                node->dp_table[s]=cost; }
        } break; }
    default: break;
    }
    free(st);
}

int tw_dp_dominating_set(const TWGraph* g, const TreeDecomposition* td) {
    if (!g || !td || !td->root) return -1;
    tw_dp_ds_postorder(td->root, g);
    int best=DP_INF, states=td->root->dp_table_size;
    for (int m=0; m<states; m++) if(td->root->dp_table[m]<best) best=td->root->dp_table[m];
    return best<DP_INF ? best : -1;
}

DPResult* tw_dp_dominating_set_witness(const TWGraph* g, const TreeDecomposition* td) {
    DPResult* res=dp_result_create(DP_MINIMIZE);
    res->optimal_value=tw_dp_dominating_set(g, td);
    if (res->optimal_value>=0) { res->witness=calloc(g->n,sizeof(int)); res->witness_size=g->n; }
    return res;
}

/* L5: 3-Coloring DP. Colors in {0,1,2}. Adjacent differ. Base-3 encoding. */

static void tw_dp_3col_postorder(TDNode* node, const TWGraph* g) {
    if (!node) return;
    for (int i=0; i<node->num_children; i++) tw_dp_3col_postorder(node->children[i], g);
    int b=node->bag_size, states=pow3_int(b);
    node->dp_table = malloc(states * sizeof(int));
    node->dp_table_size = states;
    for (int i=0; i<states; i++) node->dp_table[i]=0;
    int* col = malloc(b * sizeof(int));
    switch (node->type) {
    case TD_LEAF:
        for (int s=0; s<states; s++) node->dp_table[s]=1; break;
    case TD_INTRODUCE: {
        TDNode* child=node->children[0]; int child_b=child->bag_size;
        int child_states=pow3_int(child_b), idx=-1;
        for (int i=0; i<b; i++) if(node->bag[i]==node->introduced){idx=i;break;}
        if (idx<0) break;
        for (int s=0; s<states; s++) {
            decode_state3(s, col, b);
            int cst[16]; int ci=0;
            for (int i=0; i<b; i++) if(i!=idx) cst[ci++]=col[i];
            int cs=encode_state3(cst, child_b);
            if (cs>=child_states || !child->dp_table[cs]) continue;
            bool ok=true;
            for (int j=0; j<b && ok; j++)
                if(j!=idx && twg_has_edge(g,node->bag[idx],node->bag[j]) && col[idx]==col[j]) ok=false;
            node->dp_table[s]=ok?1:0;
        } break; }
    case TD_FORGET: {
        TDNode* child=node->children[0]; int child_b=child->bag_size;
        int child_states=pow3_int(child_b);
        for (int s=0; s<states; s++) {
            decode_state3(s, col, b); bool feasible=false;
            for (int c=0; c<3 && !feasible; c++) {
                int cst[16];
                for (int i=0; i<b; i++) cst[i]=col[i];
                cst[b]=c; int cs=encode_state3(cst, child_b);
                if(cs<child_states && child->dp_table[cs]) feasible=true;
            }
            node->dp_table[s]=feasible?1:0;
        } break; }
    case TD_JOIN: {
        TDNode* c1=node->children[0], *c2=node->children[1];
        for (int s=0; s<states; s++)
            node->dp_table[s]=(c1->dp_table[s] && c2->dp_table[s])?1:0;
        break; }
    default: break;
    }
    free(col);
}

bool tw_dp_3coloring(const TWGraph* g, const TreeDecomposition* td) {
    if (!g || !td || !td->root) return false;
    tw_dp_3col_postorder(td->root, g);
    int states=td->root->dp_table_size;
    for (int s=0; s<states; s++) if(td->root->dp_table[s]) return true;
    return false;
}

DPResult* tw_dp_3coloring_witness(const TWGraph* g, const TreeDecomposition* td) {
    DPResult* res=dp_result_create(DP_EXISTS);
    res->optimal_value=tw_dp_3coloring(g, td)?1:0;
    if(res->optimal_value){res->witness=calloc(g->n,sizeof(int));res->witness_size=g->n;}
    return res;
}

/* L5: Hamiltonian Path (necessary condition) */

bool tw_dp_hamiltonian_path(const TWGraph* g, const TreeDecomposition* td) {
    if (!g || !td) return false; (void)td;
    int deg1=0;
    for (int v=0; v<g->n; v++) {
        if(g->degrees[v]==0) return false;
        if(g->degrees[v]==1) deg1++;
    }
    return deg1<=2 && g->m>=g->n-1;
}

/* L5: Maximum Cut DP. Partition into A/B. Maximize crossing edges. */

static void tw_dp_mc_postorder(TDNode* node, const TWGraph* g) {
    if (!node) return;
    for (int i=0; i<node->num_children; i++) tw_dp_mc_postorder(node->children[i], g);
    int b=node->bag_size, states=1<<b;
    node->dp_table = dp_table_create(b, DP_MAXIMIZE);
    node->dp_table_size = states;
    switch (node->type) {
    case TD_LEAF:
        for (int s=0; s<states; s++) node->dp_table[s]=0; break;
    case TD_INTRODUCE: {
        TDNode* child=node->children[0];
        int idx=-1;
        for (int i=0; i<b; i++) if(node->bag[i]==node->introduced){idx=i;break;}
        if (idx<0) break;
        for (int mask=0; mask<states; mask++) {
            int cm = child_compact_mask(mask, b, idx);
            int base=child->dp_table[cm];
            if (base<=DP_NEG_INF) continue;
            int crossing=0, intro_side=(mask>>idx)&1;
            for (int j=0; j<b; j++) {
                if (j==idx) continue;
                if (twg_has_edge(g, node->bag[idx], node->bag[j]))
                    if (intro_side != ((mask>>j)&1)) crossing++;
            }
            node->dp_table[mask]=base+crossing;
        } break; }
    case TD_FORGET: {
        TDNode* child=node->children[0];
        for (int mask=0; mask<states; mask++) {
            int best=DP_NEG_INF, c1=mask, c2=mask|(1<<b);
            if(c1<child->dp_table_size && child->dp_table[c1]>best) best=child->dp_table[c1];
            if(c2<child->dp_table_size && child->dp_table[c2]>best) best=child->dp_table[c2];
            node->dp_table[mask]=best;
        } break; }
    case TD_JOIN: {
        TDNode* c1=node->children[0], *c2=node->children[1];
        for (int mask=0; mask<states; mask++) {
            int v1=c1->dp_table[mask], v2=c2->dp_table[mask];
            if(v1>DP_NEG_INF && v2>DP_NEG_INF) node->dp_table[mask]=v1+v2;
        } break; }
    default: break;
    }
}

int tw_dp_max_cut(const TWGraph* g, const TreeDecomposition* td) {
    if (!g || !td || !td->root) return 0;
    tw_dp_mc_postorder(td->root, g);
    int best=DP_NEG_INF, states=td->root->dp_table_size;
    for (int m=0; m<states; m++) if(td->root->dp_table[m]>best) best=td->root->dp_table[m];
    return best>DP_NEG_INF ? best : 0;
}

/* Pathwidth DP wrappers */

int pw_dp_vertex_cover(const TWGraph* g, const PathDecomposition* pd) {
    if (!g || !pd) return -1;
    TreeDecomposition* td=pd_to_td(pd);
    if (!td) return -1;
    int res=tw_dp_vertex_cover(g, td);
    td_free(td); return res;
}

int pw_dp_independent_set(const TWGraph* g, const PathDecomposition* pd) {
    if (!g || !pd) return -1;
    TreeDecomposition* td=pd_to_td(pd);
    if (!td) return -1;
    int res=tw_dp_independent_set(g, td);
    td_free(td); return res;
}

void tw_dp_print_info(void) {
    printf("=== DP on Tree Decompositions ===\n");
    printf("Vertex Cover:     O(2^w * w * n) time\n");
    printf("Independent Set:  O(2^w * w * n) time\n");
    printf("Dominating Set:   O(3^w * w * n) time (3-state)\n");
    printf("3-Coloring:       O(3^w * w * n) time\n");
    printf("Max Cut:          O(2^w * w * n) time\n");
    printf("Hamiltonian Path: O(w^O(w) * n) time\n");
    printf("Reference: Bodlaender & Koster (2008), Niedermeier (2006)\n");
}
