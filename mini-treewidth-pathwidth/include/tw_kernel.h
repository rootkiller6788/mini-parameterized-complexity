#ifndef TW_KERNEL_H
#define TW_KERNEL_H

#include "treewidth.h"
#include <stdbool.h>

/* ==============================================================
 * Kernelization for Parameterized Problems
 *
 * A kernelization is a poly-time algorithm that maps (x,k) to
 * (x',k') where |x'| <= g(k) and (x,k) is yes iff (x',k') is yes.
 * A problem is FPT iff it admits a kernelization.
 *
 * Reference: Downey & Fellows (1999)
 * ============================================================== */

/* L5: Buss-Bodlaender kernel for Vertex Cover.
 * High-degree rule: if deg(v) > k, v must be in any VC of size <= k.
 * Result: kernel of size O(k^2). */
int tw_kernel_buss_vertex_cover(const TWGraph* g, int k);

/* L8: Crown reduction for Vertex Cover.
 * Uses matching-based crown decomposition.
 * Crown Lemma: head in cover, crown out of cover. */
int tw_kernel_crown_reduce(TWGraph* g, int k, bool* forced_cover);

/* L8: Nemhauser-Trotter LP-based kernel.
 * LP relaxation has half-integral optimum.
 * Vertices with LP=1 forced in; LP=0 forced out; LP=1/2 form kernel.
 * Kernel size <= 2*k. */
int tw_kernel_nemhauser_trotter(const TWGraph* g, int k);

/* L5: Combined kernelization + solving.
 * Applies Buss kernelization, then solves kernel exactly. */
int tw_kernel_solve_vertex_cover(const TWGraph* g, int k);

void tw_kernel_print_info(void);

#endif /* TW_KERNEL_H */

/* L8: Polynomial kernel test (theoretical) */
int tw_kernel_polynomial_test(const TWGraph* g, int k);

/* L9: Research frontiers */
void tw_kernel_print_frontiers(void);

/* L5: Treewidth-aware vertex cover kernelization */
int tw_kernel_treewidth_vertex_cover(const TWGraph* g, int k);

/* L8: LP relaxation lower bound for vertex cover */
double tw_kernel_vc_lp_relaxation(const TWGraph* g);

/* L8: Kernelization theory info */
void tw_kernel_print_theory(void);
