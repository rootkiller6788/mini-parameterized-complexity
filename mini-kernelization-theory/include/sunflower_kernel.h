#ifndef SUNFLOWER_KERNEL_H
#define SUNFLOWER_KERNEL_H
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "kernel_graph.h"

/* ============================================================================
 * L4/L5: Sunflower Lemma Kernelization for d-Hitting Set
 * ============================================================================
 *
 * SUNFLOWER LEMMA (Erdos-Rado 1960):
 * Let F be a family of sets, each of size at most d. If |F| > s!(d-1)^s,
 * then F contains a sunflower with s+1 petals.
 *
 * A SUNFLOWER with core C is a collection of sets S1,...,Sp such that
 * Si intersect Sj = C for all i != j. The sets Si\C are called petals.
 *
 * APPLICATION TO KERNELIZATION (Fellows et al.):
 * For d-HITTING SET parameterized by k:
 *   Rule: If F contains a sunflower S1,...,Sk+2 with core C,
 *   then delete any one petal set from the family.
 *   Reason: Any hitting set of size k that hits k+1 petals must hit C,
 *   so we can replace all petals with just one.
 *
 * This yields a kernel with O(k^d) sets for d-HITTING SET.
 * (Implied by the sunflower lemma: if |F| > (k+1)!(d-1)^(k+1),
 *  a sunflower with k+2 petals exists.)
 *
 * Reference: Erdos & Rado (1960), "Intersection theorems for systems of sets"
 *            Flum & Grohe (2006), "Parameterized Complexity Theory", Ch.18
 *            Cygan et al. (2015), "Parameterized Algorithms", Ch.2.6
 * ============================================================================ */

/* ---- L5: Sunflower Detection ---- */
/* Detect a sunflower in a hypergraph with s+1 petals.
   s: minimum number of petals (k for kernelization, so s >= k+1)
   Returns Sunflower struct with found=true if detected. */
Sunflower* sunflower_find_bruteforce(Hypergraph* hg, int s);
Sunflower* sunflower_find_greedy(Hypergraph* hg, int s);

/* Check if a set of edges forms a sunflower */
bool sunflower_check(const int** edges, int num_edges, int* core, int* core_size);

/* ---- L5: Sunflower Kernelization Algorithm ---- */
/* Kernelize d-HITTING SET via Sunflower Lemma.
   Input: hypergraph H = (V,F) with hyperedge sizes <= d, parameter k.
   Output: reduced hypergraph H' such that:
     - (H,k) YES <=> (H',k) YES
     - |F'| <= (k+1)! * (d-1)^(k+1)  [polynomial in k for fixed d]
   Returns true on success. */
bool sunflower_kernelize(Hypergraph* hg, int k, Hypergraph** kernel_hg);

/* Apply a single sunflower reduction step:
   Find a sunflower with k+2 petals, keep one, delete the rest. */
bool sunflower_reduce_once(Hypergraph* hg, int k);

/* ---- L4: Kernel Size Bound Analysis ---- */
/* Theoretical upper bound on number of sets after sunflower kernelization.
   bound = (k+1)! * (d-1)^(k+1), where d = max edge size */
long long sunflower_size_bound(int k, int d);

/* Verify that the kernelized hypergraph satisfies the size bound */
bool sunflower_verify_bound(const Hypergraph* hg, int k);

/* ---- L6: d-Hitting Set Construction Utilities ---- */
Hypergraph* hg_create_example_3hs(int case_id);
/* Create standard test instances:
   case 1: small instance with known sunflower
   case 2: random-like instance without large sunflower
   case 3: worst-case for simple kernelizations */

#endif /* SUNFLOWER_KERNEL_H */
