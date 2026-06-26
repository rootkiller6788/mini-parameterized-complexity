#include "w_hierarchy.h"
#include "w_extensions.h"
#include "w_conversions.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int passed = 0, failed = 0;
#define T(n) printf("  TEST: %s ... ", n)
#define P() do { printf("PASS\n"); passed++; } while(0)
#define F(m) do { printf("FAIL: %s\n", m); failed++; } while(0)
#define C(c,m) do { if(c)P();else F(m); } while(0)

static void test_circuit_create(void) {
    T("wc_create"); WCircuit* wc = wc_create(5);
    C(wc != NULL, "create"); C(wc->num_inputs == 5, "inputs");
    C(wc_get_weft(wc) == 0, "weft"); wc_free(wc);
}
static void test_circuit_add(void) {
    T("wc_add_gate"); WCircuit* wc = wc_create(3);
    int in[] = {0,1,2}; int g = wc_add_gate(wc, AND_GATE, in, 3);
    C(g == 0, "idx"); C(wc_count_large_ands(wc) == 1, "large AND");
    wc_free(wc);
}
static void test_circuit_eval(void) {
    T("wc_evaluate"); WCircuit* wc = wc_create(3);
    int in[] = {0,1,2}; int g = wc_add_gate(wc, AND_GATE, in, 3);
    wc_set_output(wc, g);
    bool t[] = {true,true,true}, f[] = {true,false,true};
    C(wc_evaluate(wc, t), "AND true"); C(!wc_evaluate(wc, f), "AND false");
    wc_free(wc);
}

static void test_kclique(void) {
    T("kclique"); KCliqueInstance* ci = kclique_create(4, 3);
    kclique_set_edge(ci,0,1,1); kclique_set_edge(ci,1,2,1); kclique_set_edge(ci,0,2,1);
    C(kclique_decision(ci), "triangle"); kclique_free(ci);
}
static void test_kds(void) {
    T("kds"); KDominatingSetInstance* ds = kds_create(5, 1);
    for(int i=1;i<5;i++) kds_set_edge(ds,0,i,1);
    C(kds_decision(ds), "star center"); kds_free(ds);
}
static void test_kvc(void) {
    T("kvc"); KVertexCoverInstance* vc = kvc_create(3, 1);
    kvc_set_edge(vc,0,1,1); kvc_set_edge(vc,1,2,1);
    C(kvc_decision_bst(vc), "cover"); kvc_free(vc);
}
static void test_classify(void) {
    T("classify"); C(w_classify("k-CLIQUE")==W1_COMPLETE,"W1");
    C(w_classify("k-DOMINATING-SET")==W2_COMPLETE,"W2");
    C(w_classify("k-VERTEX-COVER")==FPT_CLASS,"FPT");
}
static void test_kernel(void) {
    T("kernel"); KVertexCoverInstance* vc = kvc_create(10, 3);
    for(int i=0;i<5;i++) kvc_set_edge(vc,i,i+1,1);
    ProblemKernel* pk = kvc_buss_kernelization(vc);
    C(pk!=NULL,"kernel"); if(pk) pk_free(pk); kvc_free(vc);
}
static void test_phf(void) {
    T("phf"); PerfectHashFamily* phf = phf_create(8, 3);
    C(phf!=NULL,"create"); if(phf) phf_free(phf);
}
static void test_mso(void) {
    T("mso"); MSOFormula* f = mso_create_atom(MSO_TRUE);
    C(f!=NULL,"atom"); if(f) mso_free(f);
}
static void test_td(void) {
    T("td"); TreeDecomposition* td = td_create_trivial(5);
    C(td!=NULL,"create"); if(td) td_free(td);
}
static void test_setcover(void) {
    T("ksc"); KSetCoverInstance* sc = ksc_create(3,3,2);
    int s0[]={0,1}, s1[]={1,2}, s2[]={0,2};
    ksc_set_elements(sc,0,s0,2); ksc_set_elements(sc,1,s1,2); ksc_set_elements(sc,2,s2,2);
    C(ksc_decision_bruteforce(sc),"cover"); ksc_free(sc);
}
static void test_eth(void) {
    T("eth"); C(eth_implies_W1_not_FPT(),"FPT!=W1");
}

static void test_fptr(void) {
    T("fptr"); FPTReduction* r = fptr_clique_to_independent_set();
    C(r!=NULL,"create"); if(r){C(fptr_is_parameter_preserving(r),"param");fptr_free(r);}
}
static void test_utils(void) {
    T("utils"); C(popcount32(0x0F)==4,"popcnt");
    bool** adj = (bool**)malloc(3*sizeof(bool*));
    for(int i=0;i<3;i++) adj[i]=(bool*)calloc(3,sizeof(bool));
    adj[0][1]=adj[1][0]=1; adj[1][2]=adj[2][1]=1;
    bool** c = graph_complement(3,adj);
    C(c!=NULL,"complement"); if(c){C(!c[0][1],"edge gone");free_adj_matrix(3,c);}
    free_adj_matrix(3,adj);
}

int main(void) {
    printf("=== W-Hierarchy Completeness Test Suite ===\n\n");
    printf("L1: Definitions\n"); test_circuit_create(); test_circuit_add(); test_circuit_eval();
    printf("\nL2: Core Concepts\n"); test_classify();
    printf("\nL4: Fundamental Theorems\n"); test_kclique(); test_kds();
    printf("\nL5: Algorithms\n"); test_kvc(); test_kernel(); test_phf();
    printf("\nL6: Canonical Problems\n"); test_setcover();
    printf("\nL8: Advanced\n"); test_mso(); test_td();
    printf("\nL9: Research Frontiers\n"); test_eth();
    printf("\nOther\n"); test_fptr(); test_utils();
    printf("\n========================================\n");
    printf("Results: %d passed, %d failed\n", passed, failed);
    return failed > 0 ? 1 : 0;
}
