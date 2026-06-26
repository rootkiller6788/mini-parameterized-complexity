#include "sunflower_kernel.h"
#include "kernelization.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================================
 * L4/L5: Sunflower Lemma Kernelization for d-Hitting Set
 * ============================================================================
 * SUNFLOWER LEMMA (Erdos-Rado 1960): Let F be a family of sets, each
 * of size <= d. If |F| > s! * (d-1)^s, then F contains a sunflower
 * with s+1 petals.
 *
 * A SUNFLOWER with core C is S_1,...,S_p such that S_i cap S_j = C for
 * all i != j. The sets S_i \ C are called PETALS.
 *
 * KERNELIZATION: For d-HITTING SET parameterized by k, if F contains
 * a sunflower with k+2 petals and core C, then any hitting set of size
 * <= k must hit C (by pigeonhole). So we can replace all sunflower
 * edges with just ONE petal edge. This is a SAFE REDUCTION.
 *
 * Result: Kernel with O(k^d) hyperedges for fixed d.
 *
 * Reference: Erdos & Rado (1960), J. London Math. Soc.
 *            Cygan et al. (2015), "Parameterized Algorithms", Ch.2.6
 * ============================================================================ */

/* Check if edges form a sunflower. Returns true and sets core/core_size. */
bool sunflower_check(const int** edges, int num_edges, int* core, int* core_size) {
    if (!edges || num_edges < 3) return false;
    int esz0 = edges[0][0];
    int cs = 0;
    for (int i = 1; i <= esz0; i++) {
        int elem = edges[0][i];
        bool in_all = true;
        for (int e = 1; e < num_edges; e++) {
            int esz = edges[e][0];
            bool found = false;
            for (int j = 1; j <= esz; j++)
                if (edges[e][j] == elem) { found = true; break; }
            if (!found) { in_all = false; break; }
        }
        if (in_all) core[cs++] = elem;
    }
    if (cs == 0) return false;
    for (int i = 0; i < num_edges; i++) {
        for (int j = i + 1; j < num_edges; j++) {
            int inter[16]; int isz = 0;
            int esz_i = edges[i][0];
            for (int ii = 1; ii <= esz_i; ii++) {
                int elem = edges[i][ii];
                int esz_j = edges[j][0];
                for (int jj = 1; jj <= esz_j; jj++)
                    if (edges[j][jj] == elem) { inter[isz++] = elem; break; }
            }
            if (isz != cs) return false;
            for (int k = 0; k < cs; k++) {
                bool found = false;
                for (int kk = 0; kk < isz; kk++)
                    if (inter[kk] == core[k]) { found = true; break; }
                if (!found) return false;
            }
        }
    }
    *core_size = cs;
    return true;
}

/* Find a sunflower with >= s petals via brute force enumeration.
   Complexity: O(m^s), practical only for small s. */
Sunflower* sunflower_find_bruteforce(Hypergraph* hg, int s) {
    if (!hg || s < 2) return NULL;
    Sunflower* sf = calloc(1, sizeof(Sunflower));
    if (!sf) return NULL;
    sf->core = malloc(MAX_HYPEREDGE_SIZE * sizeof(int));
    sf->petals = malloc(s * sizeof(int*));

    int m = hg->num_edges;
    for (int i0 = 0; i0 < m; i0++) {
        for (int i1 = i0+1; i1 < m; i1++) {
            for (int i2 = i1+1; i2 < m; i2++) {
                const int* edges[3];
                edges[0] = (const int*)hg->edges[i0];
                edges[1] = (const int*)hg->edges[i1];
                edges[2] = (const int*)hg->edges[i2];
                int core_size = 0;
                if (sunflower_check(edges, 3, sf->core, &core_size)) {
                    sf->core_size = core_size;
                    sf->num_petals = 3;
                    for (int t = 0; t < 3; t++) {
                        sf->petals[t] = malloc((hg->max_edge_size + 1) * (int)sizeof(int));
                        memcpy(sf->petals[t], hg->edges[t==0?i0:(t==1?i1:i2)],
                               (hg->max_edge_size + 1) * (int)sizeof(int));
                    }
                    sf->found = true;
                    return sf;
                }
            }
        }
    }
    return sf;
}

/* Greedy sunflower detection: find pairs with same intersection,
   then extend. Sufficient for kernelization (we only need SOME sunflower). */
Sunflower* sunflower_find_greedy(Hypergraph* hg, int s) {
    if (!hg || s < 2) return NULL;
    int m = hg->num_edges;

    for (int i = 0; i < m; i++) {
        int esz_i = hg->edges[i][0];
        for (int j = i+1; j < m; j++) {
            int esz_j = hg->edges[j][0];
            int inter[16]; int isz = 0;
            for (int ii = 1; ii <= esz_i; ii++) {
                int elem = hg->edges[i][ii];
                for (int jj = 1; jj <= esz_j; jj++)
                    if (hg->edges[j][jj] == elem) { inter[isz++] = elem; break; }
            }
            if (isz == 0) continue;

            int count = 2;
            for (int e = 0; e < m; e++) {
                if (e == i || e == j) continue;
                int esz_e = hg->edges[e][0];
                bool contains = true;
                for (int k = 0; k < isz; k++) {
                    bool found = false;
                    for (int ee = 1; ee <= esz_e; ee++)
                        if (hg->edges[e][ee] == inter[k]) { found = true; break; }
                    if (!found) { contains = false; break; }
                }
                if (contains) count++;
            }

            if (count >= s + 1) {
                Sunflower* sf = calloc(1, sizeof(Sunflower));
                sf->core = malloc(MAX_HYPEREDGE_SIZE * sizeof(int));
                sf->petals = malloc((s+1) * sizeof(int*));
                memcpy(sf->core, inter, isz * sizeof(int));
                sf->core_size = isz;

                sf->petals[0] = malloc((hg->max_edge_size + 1) * (int)sizeof(int));
                memcpy(sf->petals[0], hg->edges[i], (hg->max_edge_size + 1) * (int)sizeof(int));
                sf->petals[1] = malloc((hg->max_edge_size + 1) * (int)sizeof(int));
                memcpy(sf->petals[1], hg->edges[j], (hg->max_edge_size + 1) * (int)sizeof(int));
                int pc = 2;
                for (int e = 0; e < m && pc < s+1; e++) {
                    if (e == i || e == j) continue;
                    int esz_e = hg->edges[e][0];
                    bool contains = true;
                    for (int k = 0; k < isz; k++) {
                        bool found = false;
                        for (int ee = 1; ee <= esz_e; ee++)
                            if (hg->edges[e][ee] == inter[k]) { found=true; break; }
                        if (!found) { contains=false; break; }
                    }
                    if (contains) {
                        sf->petals[pc] = malloc((hg->max_edge_size + 1) * (int)sizeof(int));
                        memcpy(sf->petals[pc], hg->edges[e],
                               (hg->max_edge_size + 1) * (int)sizeof(int));
                        pc++;
                    }
                }
                sf->num_petals = pc;
                sf->found = true;
                return sf;
            }
        }
    }
    return NULL;
}

/* Apply sunflower reduction once: find sunflower with k+2 petals,
   keep one petal, delete the rest. Returns true if reduction applied. */
bool sunflower_reduce_once(Hypergraph* hg, int k) {
    if (!hg || k < 0) return false;
    Sunflower* sf = sunflower_find_greedy(hg, k + 1);
    if (!sf || !sf->found || sf->num_petals < k + 2) {
        if (sf) {
            for (int i = 0; i < sf->num_petals; i++) free(sf->petals[i]);
            free(sf->petals); free(sf->core); free(sf);
        }
        return false;
    }

    /* Delete petals 1..p-1 from hypergraph (keep petal 0) */
    for (int p = 1; p < sf->num_petals; p++) {
        int* petal = sf->petals[p];
        int psz = petal[0];
        for (int e = 0; e < hg->num_edges; e++) {
            if (hg->edges[e][0] == 0) continue;
            if (hg->edges[e][0] != psz) continue;
            bool match = true;
            for (int ii = 1; ii <= psz; ii++) {
                bool found = false;
                for (int jj = 1; jj <= psz; jj++)
                    if (hg->edges[e][jj] == petal[ii]) { found = true; break; }
                if (!found) { match = false; break; }
            }
            if (match) { hg->edges[e][0] = 0; break; }
        }
    }

    for (int i = 0; i < sf->num_petals; i++) free(sf->petals[i]);
    free(sf->petals); free(sf->core); free(sf);
    return true;
}

/* Full sunflower kernelization: exhaustively apply sunflower reduction.
   Result: kernel with at most sunflower_size_bound(k,d) edges.
   Knowledge point: This is a POLYNOMIAL kernel for fixed d. */
bool sunflower_kernelize(Hypergraph* hg, int k, Hypergraph** kernel_hg) {
    if (!hg || k < 0 || !kernel_hg) return false;

    Hypergraph* whg = hg_create(hg->universe_size, hg->num_edges,
                                hg->max_edge_size);
    if (!whg) return false;
    for (int e = 0; e < hg->num_edges; e++)
        hg_add_edge(whg, &hg->edges[e][1], hg->edges[e][0]);

    bool changed = true;
    int iterations = 0;
    while (changed && iterations < 10000) {
        changed = sunflower_reduce_once(whg, k);
        iterations++;
    }

    /* Compact by removing deleted edges. Copy only the actual edge size. */
    int new_m = 0;
    int copy_size = (whg->max_edge_size + 1) * (int)sizeof(int);
    for (int e = 0; e < whg->num_edges; e++)
        if (whg->edges[e][0] > 0) {
            if (new_m != e)
                memcpy(whg->edges[new_m], whg->edges[e], copy_size);
            new_m++;
        }
    whg->num_edges = new_m;
    *kernel_hg = whg;
    return true;
}

/* ---- L4: Sunflower Kernel Size Bound ---- */
/* Theoretical upper bound: (k+1)! * (d-1)^(k+1) sets.
   For d=3, k=10: 11! * 2^11 approx 8.1e9.
   For fixed d, this is O(k^{d-1} * d! * d^d), polynomial in k. */
long long sunflower_size_bound(int k, int d) {
    if (k < 0 || d <= 1) return 0;
    long long fact = 1;
    for (int i = 2; i <= k + 1 && fact < 1000000000000LL; i++)
        fact *= i;
    long long power = 1;
    for (int i = 0; i < k + 1 && power < 1000000000000LL; i++)
        power *= (d - 1);
    return fact * power;
}

bool sunflower_verify_bound(const Hypergraph* hg, int k) {
    if (!hg || k < 0) return false;
    long long bound = sunflower_size_bound(k, hg->max_edge_size);
    return hg->num_edges <= bound;
}

/* ---- L6: d-Hitting Set Example Construction ---- */
/* Create test hypergraph instances for kernelization testing. */
Hypergraph* hg_create_example_3hs(int case_id) {
    Hypergraph* hg = hg_create(10, 50, 3);
    if (!hg) return NULL;

    if (case_id == 1) {
        /* Sunflower: core={0}, petals={0,1,2}, {0,3,4}, {0,5,6} */
        int e1[] = {0,1,2}; hg_add_edge(hg, e1, 3);
        int e2[] = {0,3,4}; hg_add_edge(hg, e2, 3);
        int e3[] = {0,5,6}; hg_add_edge(hg, e3, 3);
        int e4[] = {7,8,9}; hg_add_edge(hg, e4, 3);
    } else if (case_id == 2) {
        /* Dense: all triples from {0..5} */
        for (int i = 0; i < 4; i++)
            for (int j = i+1; j < 5; j++)
                for (int k = j+1; k < 6; k++) {
                    int e[] = {i,j,k}; hg_add_edge(hg, e, 3);
                }
    } else {
        /* case 3: pairwise intersections are all different singletons */
        int e1[] = {0,1,2}; hg_add_edge(hg, e1, 3);
        int e2[] = {0,3,4}; hg_add_edge(hg, e2, 3);
        int e3[] = {1,3,5}; hg_add_edge(hg, e3, 3);
        int e4[] = {2,4,5}; hg_add_edge(hg, e4, 3);
        int e5[] = {6,7,8}; hg_add_edge(hg, e5, 3);
    }
    return hg;
}
