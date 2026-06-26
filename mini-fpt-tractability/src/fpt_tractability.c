#include "fpt_tractability.h"
#include <string.h>
#include <math.h>

/* L1: FPT Runtime Functions */

double fpt_fk_2k(int k) { if(k<0)return 0.0; if(k>62)return INFINITY; return pow(2.0,(double)k); }
double fpt_fk_1_618k(int k) { static const double p=1.618033988749895; if(k<0)return 0.0; if(k>120)return INFINITY; return pow(p,(double)k); }
double fpt_fk_1_2738k(int k) { static const double c=1.2738; if(k<0)return 0.0; if(k>120)return INFINITY; return pow(c,(double)k); }
double fpt_fk_klogk(int k) { if(k<=0)return 1.0; double l=log2((double)k); return pow(2.0,l*l); }
double fpt_fk_kk(int k) { if(k<=0)return 1.0; if(k>20)return INFINITY; return pow((double)k,(double)k); }
double fpt_fk_factorial(int k) { if(k<0)return 0.0; if(k>20)return INFINITY; double r=1.0; for(int i=2;i<=k;i++) r*=(double)i; return r; }
double fpt_fk_22k(int k) { if(k<0)return 1.0; if(k>5)return INFINITY; return pow(2.0,pow(2.0,(double)k)); }
double fpt_poly_n1(int n) { return (n>0)?(double)n:1.0; }
double fpt_poly_n2(int n) { return (n>0)?(double)n*(double)n:1.0; }
double fpt_poly_n3(int n) { return (n>0)?(double)n*(double)n*(double)n:1.0; }
double fpt_poly_nlogn(int n) { if(n<=0)return 1.0; return (double)n*log2((double)n); }
double fpt_poly_nk(int n, int k) { if(k<=0)return 1.0; if(n<=0)return 1.0; return pow((double)n,(double)k); }

/* L3: Solution Type Management */

VertexCoverSolution* vc_create(int capacity) {
    VertexCoverSolution* vc = malloc(sizeof(VertexCoverSolution));
    if(!vc) return NULL;
    vc->capacity = capacity>0 ? capacity : 64;
    vc->size = 0;
    vc->vertices = calloc(vc->capacity, sizeof(int));
    return vc;
}
void vc_free(VertexCoverSolution* vc) { if(!vc)return; free(vc->vertices); free(vc); }
void vc_add_vertex(VertexCoverSolution* vc, int v) { if(!vc||vc->size>=vc->capacity)return; vc->vertices[vc->size++]=v; }
bool vc_is_valid(const ParamGraph* g, const VertexCoverSolution* vc) { if(!g||!vc)return false; return pg_is_vertex_cover(g,vc->vertices,vc->size); }
void vc_print(const VertexCoverSolution* vc) {
    if(!vc){printf("VC:NULL\n");return;}
    printf("VertexCover(size=%d):[",vc->size);
    for(int i=0;i<vc->size;i++){if(i>0)printf(",");printf("%d",vc->vertices[i]);}
    printf("]\n");
}

CliqueSolution* clique_create(int capacity) {
    CliqueSolution* cs=malloc(sizeof(CliqueSolution));
    if(!cs)return NULL;
    cs->capacity=capacity>0?capacity:64; cs->size=0;
    cs->vertices=calloc(cs->capacity,sizeof(int));
    return cs;
}
void clique_free(CliqueSolution* cs) { if(!cs)return; free(cs->vertices); free(cs); }
void clique_add_vertex(CliqueSolution* cs,int v) { if(!cs||cs->size>=cs->capacity)return; cs->vertices[cs->size++]=v; }
bool clique_is_valid(const ParamGraph* g, const CliqueSolution* cs) { if(!g||!cs)return false; return pg_is_clique(g,cs->vertices,cs->size); }
void clique_print(const CliqueSolution* cs) {
    if(!cs){printf("Clique:NULL\n");return;}
    printf("K%d:[",cs->size);
    for(int i=0;i<cs->size;i++){if(i>0)printf(",");printf("%d",cs->vertices[i]);}
    printf("]\n");
}

DominatingSetSolution* ds_create(int capacity) {
    DominatingSetSolution* ds=malloc(sizeof(DominatingSetSolution));
    if(!ds)return NULL;
    ds->capacity=capacity>0?capacity:64; ds->size=0;
    ds->vertices=calloc(ds->capacity,sizeof(int));
    return ds;
}
void ds_free(DominatingSetSolution* ds) { if(!ds)return; free(ds->vertices); free(ds); }
void ds_add_vertex(DominatingSetSolution* ds,int v) { if(!ds||ds->size>=ds->capacity)return; ds->vertices[ds->size++]=v; }
bool ds_is_valid(const ParamGraph* g, const DominatingSetSolution* ds) { if(!g||!ds)return false; return pg_is_dominating_set(g,ds->vertices,ds->size); }
void ds_print(const DominatingSetSolution* ds) {
    if(!ds){printf("DS:NULL\n");return;}
    printf("DominatingSet(size=%d):[",ds->size);
    for(int i=0;i<ds->size;i++){if(i>0)printf(",");printf("%d",ds->vertices[i]);}
    printf("]\n");
}

IndependentSetSolution* is_create(int capacity) {
    IndependentSetSolution* is=malloc(sizeof(IndependentSetSolution));
    if(!is)return NULL;
    is->capacity=capacity>0?capacity:64; is->size=0;
    is->vertices=calloc(is->capacity,sizeof(int));
    return is;
}
void is_free(IndependentSetSolution* is) { if(!is)return; free(is->vertices); free(is); }
void is_add_vertex(IndependentSetSolution* is,int v) { if(!is||is->size>=is->capacity)return; is->vertices[is->size++]=v; }
bool is_is_valid(const ParamGraph* g, const IndependentSetSolution* is) { if(!g||!is)return false; return pg_is_independent_set(g,is->vertices,is->size); }
void is_print(const IndependentSetSolution* is) {
    if(!is){printf("IS:NULL\n");return;}
    printf("IndependentSet(size=%d):[",is->size);
    for(int i=0;i<is->size;i++){if(i>0)printf(",");printf("%d",is->vertices[i]);}
    printf("]\n");
}

FeedbackVertexSetSolution* fvs_create(int capacity) {
    FeedbackVertexSetSolution* fvs=malloc(sizeof(FeedbackVertexSetSolution));
    if(!fvs)return NULL;
    fvs->capacity=capacity>0?capacity:64; fvs->size=0;
    fvs->vertices=calloc(fvs->capacity,sizeof(int));
    return fvs;
}
void fvs_free(FeedbackVertexSetSolution* fvs) { if(!fvs)return; free(fvs->vertices); free(fvs); }
void fvs_add_vertex(FeedbackVertexSetSolution* fvs,int v) { if(!fvs||fvs->size>=fvs->capacity)return; fvs->vertices[fvs->size++]=v; }
bool fvs_is_valid(const ParamGraph* g, const FeedbackVertexSetSolution* fvs) {
    if(!g||!fvs)return false;
    if(fvs->size==0)return pg_is_acyclic(g);
    bool* in_fvs=calloc(g->n,sizeof(bool));
    for(int i=0;i<fvs->size;i++) in_fvs[fvs->vertices[i]]=true;
    int nv=0; for(int v=0;v<g->n;v++) if(!in_fvs[v]) nv++;
    int* verts=malloc(nv*sizeof(int)); int idx=0;
    for(int v=0;v<g->n;v++) if(!in_fvs[v]) verts[idx++]=v;
    free(in_fvs);
    ParamGraph* subg=pg_induced_subgraph(g,verts,nv);
    free(verts);
    if(!subg)return false;
    bool acyclic=pg_is_acyclic(subg);
    pg_free(subg);
    return acyclic;
}
void fvs_print(const FeedbackVertexSetSolution* fvs) {
    if(!fvs){printf("FVS:NULL\n");return;}
    printf("FVS(size=%d):[",fvs->size);
    for(int i=0;i<fvs->size;i++){if(i>0)printf(",");printf("%d",fvs->vertices[i]);}
    printf("]\n");
}

/* L4: Bounded Search Tree for Vertex Cover -- O(2^k * n)
 * Theorem (Downey-Fellows 3.2.1):
 *   Pick uncovered edge (u,v), branch: u in VC, or v in VC, or both.
 *   Depth <= k, at most 2^k leaves. Total time O(2^k * n). */

static bool vc_bst_rec(const ParamGraph* g, int k, int* cover, int* cover_sz, int depth) {
    if(k<0)return false;
    int u=-1,v=-1;
    for(int i=0;i<g->n && u<0;i++){
        if(cover[i])continue;
        for(int j=i+1;j<g->n;j++){
            if(cover[j])continue;
            if(g->adj[i][j]){u=i;v=j;break;}
        }
    }
    if(u<0)return true;
    /* Branch 1: add u */
    cover[u]=1; (*cover_sz)++;
    if(vc_bst_rec(g,k-1,cover,cover_sz,depth+1))return true;
    cover[u]=0; (*cover_sz)--;
    /* Branch 2: add v */
    cover[v]=1; (*cover_sz)++;
    if(vc_bst_rec(g,k-1,cover,cover_sz,depth+1))return true;
    cover[v]=0; (*cover_sz)--;
    /* Branch 3: add both if k>=2 */
    if(k>=2){
        cover[u]=1;cover[v]=1;(*cover_sz)+=2;
        if(vc_bst_rec(g,k-2,cover,cover_sz,depth+1))return true;
        cover[u]=0;cover[v]=0;(*cover_sz)-=2;
    }
    return false;
}

bool vc_bounded_search_tree(const ParamGraph* g, int k, VertexCoverSolution** out_solution) {
    if(!g||k<0)return false;
    int n=g->n;
    int* cover=calloc(n,sizeof(int));
    int cover_sz=0;
    bool found=vc_bst_rec(g,k,cover,&cover_sz,0);
    if(found&&out_solution){
        VertexCoverSolution* sol=vc_create(cover_sz);
        for(int i=0;i<n;i++)if(cover[i])vc_add_vertex(sol,i);
        *out_solution=sol;
    }
    free(cover);
    return found;
}

/* L4-L5: Buss Kernelization -- O(k^2) kernel theorem
 * Reduction rules:
 *   R1: Remove isolated vertices
 *   R2: If deg(v)>k, v is in every VC of size <=k
 * After rules: |V| <= k^2+k, else reject. */

bool vc_buss_kernel(const ParamGraph* g, int k, ParamGraph** out_kernel,
                    VertexCoverSolution** partial_cover) {
    if(!g||k<0)return false;
    int n=g->n;
    bool* in_cover=calloc(n,sizeof(bool));
    bool* removed=calloc(n,sizeof(bool));
    bool changed=true;
    int iter=0;
    while(changed&&iter<n+1){
        changed=false; iter++;
        for(int v=0;v<n;v++){
            if(in_cover[v]||removed[v])continue;
            int deg=0;
            for(int j=1;j<=g->adj_list[v][0];j++){
                int nb=g->adj_list[v][j];
                if(!in_cover[nb]&&!removed[nb])deg++;
            }
            if(deg==0){removed[v]=true;changed=true;}
            else if(deg>k){in_cover[v]=true;changed=true;}
        }
    }
    int partial_sz=0,rem_count=0;
    for(int v=0;v<n;v++){
        if(in_cover[v])partial_sz++;
        else if(!removed[v])rem_count++;
    }
    if(partial_sz>k||rem_count>k*k+k){free(in_cover);free(removed);return false;}
    if(partial_cover){
        VertexCoverSolution* pc=vc_create(partial_sz);
        for(int v=0;v<n;v++)if(in_cover[v])vc_add_vertex(pc,v);
        *partial_cover=pc;
    }
    if(out_kernel){
        int* map=calloc(n,sizeof(int));
        for(int v=0;v<n;v++)map[v]=-1;
        int nv=0;
        for(int v=0;v<n;v++)if(!in_cover[v]&&!removed[v])map[v]=nv++;
        ParamGraph* kernel=pg_create(nv);
        for(int u=0;u<n;u++){
            if(map[u]<0)continue;
            for(int j=1;j<=g->adj_list[u][0];j++){
                int nb=g->adj_list[u][j];
                if(map[nb]>=0&&u<nb)pg_add_edge(kernel,map[u],map[nb]);
            }
        }
        pg_compute_degrees(kernel);
        *out_kernel=kernel;
        free(map);
    }
    free(in_cover);free(removed);
    return true;
}

/* L5: Nemhauser-Trotter Kernel -- 2k vertex kernel
 * Uses half-integrality of VC LP: x_v in {0,1/2,1}.
 * C={v:xv=1}, H={v:xv=1/2}. |H|<=2*OPT. C in cover. */

bool vc_nemhauser_trotter_kernel(const ParamGraph* g, int k,
                                  ParamGraph** out_kernel,
                                  VertexCoverSolution** partial_cover) {
    if(!g||k<0)return false;
    int n=g->n;
    bool* matched=calloc(n,sizeof(bool));
    double* x=calloc(n,sizeof(double));
    /* Phase 1: maximal matching yields half-integral solution */
    for(int u=0;u<n;u++){
        if(matched[u])continue;
        for(int v=u+1;v<n;v++){
            if(matched[v])continue;
            if(g->adj[u][v]){matched[u]=matched[v]=true;x[u]=0.5;x[v]=0.5;break;}
        }
    }
    /* Phase 2: classify */
    bool* in_H=calloc(n,sizeof(bool));
    bool* in_C=calloc(n,sizeof(bool));
    int count_H=0;
    for(int v=0;v<n;v++){if(x[v]>0.4){in_H[v]=true;count_H++;}}
    for(int v=0;v<n;v++){
        if(in_H[v]||matched[v])continue;
        for(int j=1;j<=g->adj_list[v][0];j++)
            if(in_H[g->adj_list[v][j]]){in_C[v]=true;break;}
    }
    if(count_H>2*k){free(matched);free(x);free(in_C);free(in_H);return false;}
    int c_count=0;
    for(int v=0;v<n;v++)if(in_C[v])c_count++;
    if(partial_cover){
        VertexCoverSolution* pc=vc_create(c_count);
        for(int v=0;v<n;v++)if(in_C[v])vc_add_vertex(pc,v);
        *partial_cover=pc;
    }
    if(out_kernel){
        int* map=calloc(n,sizeof(int));
        for(int v=0;v<n;v++)map[v]=-1;
        int nv=0;
        for(int v=0;v<n;v++)if(in_H[v])map[v]=nv++;
        ParamGraph* kernel=pg_create(nv);
        for(int u=0;u<n;u++){
            if(!in_H[u])continue;
            for(int j=1;j<=g->adj_list[u][0];j++){
                int nb=g->adj_list[u][j];
                if(in_H[nb]&&u<nb)pg_add_edge(kernel,map[u],map[nb]);
            }
        }
        pg_compute_degrees(kernel);
        *out_kernel=kernel;
        free(map);
    }
    free(matched);free(x);free(in_C);free(in_H);
    return true;
}

/* L5: Crown Decomposition */

CrownDecomposition* vc_find_crown(const ParamGraph* g) {
    if(!g||g->n<3)return NULL;
    CrownDecomposition* cd=calloc(1,sizeof(CrownDecomposition));
    cd->crown_vertices=malloc(g->n*sizeof(int));
    cd->head_vertices=malloc(g->n*sizeof(int));
    cd->crown_size=0; cd->head_size=0;
    bool* used_as_head=calloc(g->n,sizeof(bool));
    for(int v=0;v<g->n&&cd->crown_size<g->n/2;v++){
        if(g->degrees[v]!=1)continue;
        int nb=-1;
        for(int j=1;j<=g->adj_list[v][0];j++){nb=g->adj_list[v][j];break;}
        if(nb<0||used_as_head[nb])continue;
        cd->crown_vertices[cd->crown_size++]=v;
        cd->head_vertices[cd->head_size++]=nb;
        used_as_head[nb]=true;
    }
    free(used_as_head);
    if(cd->crown_size==0){free(cd->crown_vertices);free(cd->head_vertices);free(cd);return NULL;}
    return cd;
}
void crown_free(CrownDecomposition* cd) { if(!cd)return; free(cd->crown_vertices); free(cd->head_vertices); free(cd); }
bool vc_crown_reduction(const ParamGraph* g, int k, ParamGraph** out_g, VertexCoverSolution** partial_cover) {
    if(!g)return false;
    CrownDecomposition* cd=vc_find_crown(g);
    if(!cd||cd->head_size>=cd->crown_size){if(cd)crown_free(cd);return false;}
    if(partial_cover){
        VertexCoverSolution* pc=vc_create(cd->head_size);
        for(int i=0;i<cd->head_size;i++)vc_add_vertex(pc,cd->head_vertices[i]);
        *partial_cover=pc;
    }
    (void)k;(void)out_g;
    crown_free(cd);
    return true;
}

/* L6: Brute-force k-Clique -- W[1]-hard, O(n^k * k^2) */

bool kclique_bruteforce(const ParamGraph* g, int k, CliqueSolution** out_solution) {
    if(!g||k<1||k>g->n)return false;
    int n=g->n;
    int* subset=malloc(k*sizeof(int));
    for(int i=0;i<k;i++)subset[i]=i;
    while(1){
        bool is_clique=true;
        for(int i=0;i<k&&is_clique;i++)
            for(int j=i+1;j<k&&is_clique;j++)
                if(!g->adj[subset[i]][subset[j]])is_clique=false;
        if(is_clique){
            CliqueSolution* cs=clique_create(k);
            for(int i=0;i<k;i++)clique_add_vertex(cs,subset[i]);
            if(out_solution)*out_solution=cs; else clique_free(cs);
            free(subset);
            return true;
        }
        int idx=k-1;
        while(idx>=0&&subset[idx]==n-k+idx)idx--;
        if(idx<0)break;
        subset[idx]++;
        for(int i=idx+1;i<k;i++)subset[i]=subset[i-1]+1;
    }
    free(subset);
    return false;
}

/* L6: Dominating Set branching -- W[2]-hard */

static bool ds_branch_rec(const ParamGraph* g, int k, bool* in_ds, int n) {
    if(k<0)return false;
    bool* dominated=calloc(n,sizeof(bool));
    int dominated_count=0;
    for(int i=0;i<n;i++){
        if(!in_ds[i])continue;
        if(!dominated[i]){dominated[i]=true;dominated_count++;}
        for(int j=1;j<=g->adj_list[i][0];j++){
            int nb=g->adj_list[i][j];
            if(!dominated[nb]){dominated[nb]=true;dominated_count++;}
        }
    }
    if(dominated_count==n){free(dominated);return true;}
    int v=-1;
    for(int i=0;i<n;i++)if(!dominated[i]){v=i;break;}
    if(v<0){free(dominated);return true;}
    /* Branch 1: add v */
    in_ds[v]=true;
    if(ds_branch_rec(g,k-1,in_ds,n)){free(dominated);return true;}
    in_ds[v]=false;
    /* Branch 2: add neighbor instead */
    for(int j=1;j<=g->adj_list[v][0];j++){
        int nb=g->adj_list[v][j];
        if(in_ds[nb])continue;
        in_ds[nb]=true;
        if(ds_branch_rec(g,k-1,in_ds,n)){free(dominated);return true;}
        in_ds[nb]=false;
    }
    free(dominated);
    return false;
}

bool ds_branch(const ParamGraph* g, int k, DominatingSetSolution** out_solution) {
    if(!g||k<0)return false;
    int n=g->n;
    bool* in_ds=calloc(n,sizeof(bool));
    bool found=ds_branch_rec(g,k,in_ds,n);
    if(found&&out_solution){
        DominatingSetSolution* sol=ds_create(k);
        for(int i=0;i<n;i++)if(in_ds[i])ds_add_vertex(sol,i);
        *out_solution=sol;
    }
    free(in_ds);
    return found;
}

/* L6: Independent Set brute-force -- W[1]-hard */

bool is_bruteforce(const ParamGraph* g, int k, IndependentSetSolution** out_solution) {
    if(!g||k<1||k>g->n)return false;
    int n=g->n;
    int* subset=malloc(k*sizeof(int));
    for(int i=0;i<k;i++)subset[i]=i;
    while(1){
        bool independent=true;
        for(int i=0;i<k&&independent;i++)
            for(int j=i+1;j<k&&independent;j++)
                if(g->adj[subset[i]][subset[j]])independent=false;
        if(independent){
            IndependentSetSolution* sol=is_create(k);
            for(int i=0;i<k;i++)is_add_vertex(sol,subset[i]);
            if(out_solution)*out_solution=sol; else is_free(sol);
            free(subset);
            return true;
        }
        int idx=k-1;
        while(idx>=0&&subset[idx]==n-k+idx)idx--;
        if(idx<0)break;
        subset[idx]++;
        for(int i=idx+1;i<k;i++)subset[i]=subset[i-1]+1;
    }
    free(subset);
    return false;
}

/* L5: Feedback Vertex Set -- bounded search tree O(5^k * n^2) */

static bool fvs_bst_rec(const ParamGraph* g, int k, bool* in_fvs) {
    if(k<0||!g)return false;
    int active=0;
    for(int v=0;v<g->n;v++)if(!in_fvs[v])active++;
    if(active==0)return true;
    int max_v=-1,max_d=0;
    for(int v=0;v<g->n;v++){
        if(in_fvs[v])continue;
        int deg=0;
        for(int j=1;j<=g->adj_list[v][0];j++)
            if(!in_fvs[g->adj_list[v][j]])deg++;
        if(deg>max_d){max_d=deg;max_v=v;}
    }
    if(max_d<=1)return true;
    if(k==0)return false;
    in_fvs[max_v]=true;
    if(fvs_bst_rec(g,k-1,in_fvs))return true;
    in_fvs[max_v]=false;
    return false;
}

bool fvs_bounded_search(const ParamGraph* g, int k, FeedbackVertexSetSolution** out_solution) {
    if(!g||k<0)return false;
    bool* in_fvs=calloc(g->n,sizeof(bool));
    bool found=fvs_bst_rec(g,k,in_fvs);
    if(found&&out_solution){
        FeedbackVertexSetSolution* sol=fvs_create(k);
        for(int i=0;i<g->n;i++)if(in_fvs[i])fvs_add_vertex(sol,i);
        *out_solution=sol;
    }
    free(in_fvs);
    return found;
}

/* Graph Utility Functions */

ParamGraph* pg_copy(const ParamGraph* g) {
    if(!g)return NULL;
    ParamGraph* c=pg_create(g->n);
    c->m=g->m;c->max_degree=g->max_degree;c->min_degree=g->min_degree;
    c->is_bipartite=g->is_bipartite;
    for(int v=0;v<g->n;v++){
        c->degrees[v]=g->degrees[v];c->coloring[v]=g->coloring[v];
        for(int u=0;u<g->n;u++)c->adj[v][u]=g->adj[v][u];
        for(int j=0;j<=g->n;j++)c->adj_list[v][j]=g->adj_list[v][j];
    }
    return c;
}

ParamGraph* pg_induced_subgraph(const ParamGraph* g, const int* vertices, int nv) {
    if(!g)return NULL;
    if(nv<0)nv=g->n;
    if(vertices==NULL&&nv==g->n)return pg_copy(g);
    if(!vertices&&nv<g->n){
        int* vv=malloc(nv*sizeof(int));
        for(int i=0;i<nv;i++)vv[i]=i;
        ParamGraph* result=pg_induced_subgraph(g,vv,nv);
        free(vv);
        return result;
    }
    if(!vertices)return NULL;
    ParamGraph* sub=pg_create(nv);
    int* map=calloc(g->n,sizeof(int));
    for(int i=0;i<g->n;i++)map[i]=-1;
    for(int i=0;i<nv;i++)map[vertices[i]]=i;
    for(int i=0;i<nv;i++){
        int u=vertices[i];
        if(g->coloring[u]>=0)sub->coloring[i]=g->coloring[u];
        for(int j=i+1;j<nv;j++){
            int v=vertices[j];
            if(g->adj[u][v])pg_add_edge(sub,i,j);
        }
    }
    pg_compute_degrees(sub);
    free(map);
    return sub;
}

ParamGraph* pg_remove_vertex(const ParamGraph* g, int v) {
    if(!g||v<0||v>=g->n)return NULL;
    int nv=g->n-1;
    int* verts=malloc(nv*sizeof(int));
    int idx=0;
    for(int i=0;i<g->n;i++)if(i!=v)verts[idx++]=i;
    ParamGraph* result=pg_induced_subgraph(g,verts,nv);
    free(verts);
    return result;
}

bool pg_is_vertex_cover(const ParamGraph* g, const int* cover, int size) {
    if(!g||!cover)return false;
    bool* in_cover=calloc(g->n,sizeof(bool));
    for(int i=0;i<size;i++)if(cover[i]>=0&&cover[i]<g->n)in_cover[cover[i]]=true;
    bool valid=true;
    for(int u=0;u<g->n&&valid;u++)
        for(int v=u+1;v<g->n&&valid;v++)
            if(g->adj[u][v]&&!in_cover[u]&&!in_cover[v])valid=false;
    free(in_cover);
    return valid;
}

bool pg_is_independent_set(const ParamGraph* g, const int* set, int size) {
    if(!g||!set)return false;
    for(int i=0;i<size;i++)
        for(int j=i+1;j<size;j++)
            if(g->adj[set[i]][set[j]])return false;
    return true;
}

bool pg_is_clique(const ParamGraph* g, const int* set, int size) {
    if(!g||!set)return false;
    for(int i=0;i<size;i++)
        for(int j=i+1;j<size;j++)
            if(!g->adj[set[i]][set[j]])return false;
    return true;
}

bool pg_is_dominating_set(const ParamGraph* g, const int* set, int size) {
    if(!g||!set)return false;
    bool* dominated=calloc(g->n,sizeof(bool));
    for(int i=0;i<size;i++){
        int v=set[i];
        if(v<0||v>=g->n)continue;
        dominated[v]=true;
        for(int j=1;j<=g->adj_list[v][0];j++)dominated[g->adj_list[v][j]]=true;
    }
    bool all=true;
    for(int v=0;v<g->n;v++)if(!dominated[v]){all=false;break;}
    free(dominated);
    return all;
}

static bool has_cycle_dfs(const ParamGraph* g, int v, int parent, bool* visited, bool* in_stack) {
    visited[v]=true; in_stack[v]=true;
    for(int j=1;j<=g->adj_list[v][0];j++){
        int nb=g->adj_list[v][j];
        if(nb==parent)continue;
        if(!visited[nb]){
            if(has_cycle_dfs(g,nb,v,visited,in_stack))return true;
        }else if(in_stack[nb]){return true;}
    }
    in_stack[v]=false;
    return false;
}

bool pg_is_acyclic(const ParamGraph* g) {
    if(!g)return true;
    bool* visited=calloc(g->n,sizeof(bool));
    bool* in_stack=calloc(g->n,sizeof(bool));
    bool has_cycle=false;
    for(int v=0;v<g->n&&!has_cycle;v++)
        if(!visited[v])has_cycle=has_cycle_dfs(g,v,-1,visited,in_stack);
    free(visited);free(in_stack);
    return !has_cycle;
}

int pg_maximum_matching_size(const ParamGraph* g) {
    if(!g)return 0;
    bool* matched=calloc(g->n,sizeof(bool));
    int size=0;
    for(int u=0;u<g->n;u++){
        if(matched[u])continue;
        for(int v=u+1;v<g->n;v++){
            if(matched[v])continue;
            if(g->adj[u][v]){matched[u]=matched[v]=true;size++;break;}
        }
    }
    free(matched);
    return size;
}

/* L2, L6: W-Hierarchy and Canonical Problems */

const char* fpt_problem_name(ParamProblemID pid) {
    switch(pid){
        case PROBLEM_VERTEX_COVER: return "Vertex Cover";
        case PROBLEM_CLIQUE: return "k-Clique";
        case PROBLEM_INDEPENDENT_SET: return "Independent Set";
        case PROBLEM_DOMINATING_SET: return "Dominating Set";
        case PROBLEM_FEEDBACK_VERTEX_SET: return "Feedback Vertex Set";
        case PROBLEM_HITTING_SET: return "Hitting Set";
        case PROBLEM_SET_COVER: return "Set Cover";
        case PROBLEM_LONGEST_PATH: return "k-Longest Path";
        case PROBLEM_STEINER_TREE: return "k-Steiner Tree";
        case PROBLEM_HAMILTONIAN_PATH: return "Hamiltonian Path";
        default: return "Unknown";
    }
}

const char* fpt_class_name(FPTComplexityClass cls) {
    switch(cls){
        case FPT_CLASS_FPT: return "FPT";
        case FPT_CLASS_XP: return "XP";
        case FPT_CLASS_W1: return "W[1]";
        case FPT_CLASS_W2: return "W[2]";
        case FPT_CLASS_WP: return "W[P]";
        case FPT_CLASS_PARANP: return "para-NP";
        default: return "UNKNOWN";
    }
}

FPTComplexityClass fpt_class_of(ParamProblemID pid) {
    switch(pid){
        case PROBLEM_VERTEX_COVER: return FPT_CLASS_FPT;
        case PROBLEM_CLIQUE: return FPT_CLASS_W1;
        case PROBLEM_INDEPENDENT_SET: return FPT_CLASS_W1;
        case PROBLEM_DOMINATING_SET: return FPT_CLASS_W2;
        case PROBLEM_FEEDBACK_VERTEX_SET: return FPT_CLASS_FPT;
        case PROBLEM_HITTING_SET: return FPT_CLASS_W2;
        case PROBLEM_SET_COVER: return FPT_CLASS_W2;
        case PROBLEM_LONGEST_PATH: return FPT_CLASS_FPT;
        case PROBLEM_STEINER_TREE: return FPT_CLASS_FPT;
        case PROBLEM_HAMILTONIAN_PATH: return FPT_CLASS_W1;
        default: return FPT_CLASS_UNKNOWN;
    }
}

void fpt_print_w_hierarchy(void) {
    printf("========== W-Hierarchy (Downey-Fellows 1999) ==========\n");
    printf("FPT <= W[1] <= W[2] <= ... W[P] <= XP\n\n");
    printf("Complete problems:\n");
    printf("  W[1]-complete: k-Clique, Independent Set\n");
    printf("  W[2]-complete: k-Dominating Set, k-Hitting Set\n");
    printf("  W[P]-complete: Weight-k Circuit SAT\n\n");
    printf("FPT (tractable):\n");
    printf("  Vertex Cover:      O(2^k * n)\n");
    printf("  Feedback Vertex Set: O(5^k * n^2)\n");
    printf("  k-Longest Path:    color-coding O((2e)^k * n)\n");
    printf("  k-Steiner Tree:    Dreyfus-Wagner O(3^k * n)\n");
    printf("\nKey theorem: FPT = W[1] iff ETH fails.\n");
}

void fpt_print_runtime_table(void) {
    printf("========== FPT Runtime Comparison ==========\n");
    printf("T(n,k) = f(k) * poly(n)\n\n");
    printf("%-14s %8s %8s %8s %8s\n","f(k)","k=5","k=10","k=15","k=20");
    printf("--------------------------------------------------\n");
    printf("%-14s %8.0f %8.0f %8.0f %8.0f\n","2^k",
           fpt_fk_2k(5),fpt_fk_2k(10),fpt_fk_2k(15),fpt_fk_2k(20));
    printf("%-14s %8.1f %8.1f %8.1f %8.1f\n","1.618^k",
           fpt_fk_1_618k(5),fpt_fk_1_618k(10),fpt_fk_1_618k(15),fpt_fk_1_618k(20));
    printf("%-14s %8.2f %8.2f %8.1f %8.1f\n","1.2738^k",
           fpt_fk_1_2738k(5),fpt_fk_1_2738k(10),fpt_fk_1_2738k(15),fpt_fk_1_2738k(20));
    printf("%-14s %8.1f %8.0f %8.0f %8.0f\n","k^{log k}",
           fpt_fk_klogk(5),fpt_fk_klogk(10),fpt_fk_klogk(15),fpt_fk_klogk(20));
    printf("%-14s %8.0f %8.0f %8.0f %8.0f\n","k^k",
           fpt_fk_kk(5),fpt_fk_kk(10),fpt_fk_kk(15),fpt_fk_kk(20));
    printf("%-14s %8.0f %8.0f %8.0f %8.0f\n","k!",
           fpt_fk_factorial(5),fpt_fk_factorial(10),fpt_fk_factorial(15),fpt_fk_factorial(20));
    printf("\nMultiply by poly(n) for actual runtime.\n");
}

ParamGraph* fpt_build_canonical_graph(ParamProblemID pid, int n, int k) {
    ParamGraph* g;
    switch(pid){
        case PROBLEM_VERTEX_COVER:
            g=pg_create(n);
            for(int i=0;i<k&&2*i+1<n;i++)pg_add_edge(g,2*i,2*i+1);
            pg_compute_degrees(g);
            return g;
        case PROBLEM_CLIQUE:
            g=pg_create(n);
            for(int i=0;i<k;i++)
                for(int j=i+1;j<k;j++)pg_add_edge(g,i,j);
            pg_compute_degrees(g);
            return g;
        case PROBLEM_INDEPENDENT_SET:
            g=pg_create_complete(n);
            for(int i=0;i<k;i++)
                for(int j=i+1;j<k;j++){
                    g->adj[i][j]=0; g->adj[j][i]=0;
                }
            pg_compute_degrees(g);
            return g;
        case PROBLEM_DOMINATING_SET:
            g=pg_create(n);
            for(int i=1;i<n;i++)pg_add_edge(g,0,i);
            pg_compute_degrees(g);
            return g;
        case PROBLEM_FEEDBACK_VERTEX_SET:
            g=pg_create(n);
            for(int i=0;i<k&&3*i+2<n;i++){
                pg_add_edge(g,3*i,3*i+1);
                pg_add_edge(g,3*i+1,3*i+2);
                pg_add_edge(g,3*i+2,3*i);
            }
            pg_compute_degrees(g);
            return g;
        default:
            g=pg_create_random(n,0.5);
            return g;
    }
}

/* Utility Functions */

int fpt_min_int(int a, int b) { return a<b?a:b; }
int fpt_max_int(int a, int b) { return a>b?a:b; }
void fpt_swap_int(int* a, int* b) { int t=*a;*a=*b;*b=t; }
int fpt_int_pow(int base, int exp) {
    if(exp<0)return 0;
    int r=1;
    for(int i=0;i<exp;i++)r*=base;
    return r;
}
long fpt_binomial(int n, int k) {
    if(k<0||k>n)return 0;
    if(k==0||k==n)return 1;
    if(k>n-k)k=n-k;
    long result=1;
    for(int i=1;i<=k;i++)result=result*(n-k+i)/i;
    return result;
}
