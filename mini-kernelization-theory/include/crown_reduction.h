#ifndef CROWN_REDUCTION_H
#define CROWN_REDUCTION_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "kernelization.h"
#include "kernel_graph.h"

/* ============================================================================
 * L4/L5: Crown Reduction — Fundamental Kernelization Theorem
 * ============================================================================
 *
 * CROWN DECOMPOSITION THEOREM (Abu-Khzam, Collins, Fellows, Langston,
 *   Suters, Symons 2004):
 * Let G be a graph. A CROWN DECOMPOSITION is a partition (H, C, R) of V(G)
 * such that:
 *   1. H is a separator (no edges between C and R)
 *   2. C is an independent set
 *   3. There is a matching from H into C that saturates H
 *
 * CROWN REDUCTION RULE: If G has crown decomposition (H, C, R),
 * then (G, k) -> (G[R], k - |H|) is a safe reduction for Vertex Cover.
 *
 * This is one of the most powerful reduction rules for Vertex Cover.
 * Crown decomposition generalizes the Nemhauser-Trotter theorem and
 * achieves kernel size 3k for Vertex Cover.
 *
 * Reference: Abu-Khzam et al. (2004), "Crown structures for Vertex Cover",
 *            J. Algorithms (later extended to dual parameterization)
 *            Cygan et al. (2015), "Parameterized Algorithms", Ch.2.5
 * ============================================================================ */

/* ---- L4: Crown Decomposition Representation ---- */
typedef struct {
    int*   head;               /* head vertices (H) — connected to crown  */
    int    head_size;           /* |H|                                     */
    int*   crown;              /* crown vertices (C) — independent set    */
    int    crown_size;          /* |C|                                     */
    int*   rest;               /* rest vertices (R) — kernel              */
    int    rest_size;           /* |R|                                     */
    int*   matching_h_to_c;    /* injective map H -> C saturating H        */
    bool   is_valid;           /* does this satisfy all crown conditions?  */
} CrownDecomposition;

CrownDecomposition* crown_create(void);
void crown_free(CrownDecomposition* cd);
void crown_print(const CrownDecomposition* cd);
bool crown_validate(const CrownDecomposition* cd, const KernelGraph* g);

/* ---- L5: Crown Finding Algorithms ---- */

/* Method 1: Find crown via bipartite matching.
   Build bipartite graph: left = V, right = V.
   Edge (u,v) exists iff uv in E(G).
   Find maximum matching, then compute crown from Dulmage-Mendelsohn. */
bool crown_find_via_matching(const KernelGraph* g, CrownDecomposition** cd_out);

/* Method 2: Find crown via LP relaxation (half-integral).
   The LP: min sum x_v, s.t. x_u + x_v >= 1 for all uv in E, x_v in [0,1].
   Vertex cover LP has half-integral optimal solutions.
   Partition vertices by LP value into C={v: x_v=0}, H={v: x_v=1},
   and fractional. This gives the Nemhauser-Trotter decomposition. */
bool crown_find_via_lp(const KernelGraph* g, CrownDecomposition** cd_out);

/* Method 3: Greedy crown finder.
   Find a maximal matching M.
   Let H be all matched vertices reachable from unmatched vertices
     in left part via alternating paths.
   Let C be neighbors of H.
   Then (H, C) is a crown if H separates C from rest. */
bool crown_find_greedy(const KernelGraph* g, CrownDecomposition** cd_out);

/* ---- L5: Apply Crown Reduction ---- */
/* Given a graph G and parameter k, repeatedly find and apply crown
   reductions until none exist. Returns reduced graph and updated k.
   Complexity: O(n^2.5) for the matching-based method. */
bool kernel_crown_exhaustive(const KernelGraph* g, int* k,
                             KernelGraph** kernel);

/* ---- L4: Crown Size Analysis ---- */
/* Theoretical bounds for kernel size after crown reduction:
   - Maximum kernel has at most 3k vertices
   - If no crown exists in (G,k), then G has at most 3k vertices
     (proved via LP duality) */
int  crown_kernel_size_bound(int k);
bool crown_has_no_crown_bound(const KernelGraph* g, int k, int* bound);

#endif /* CROWN_REDUCTION_H */
