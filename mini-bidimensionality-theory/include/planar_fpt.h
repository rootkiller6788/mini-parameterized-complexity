#ifndef PLANAR_FPT_H
#define PLANAR_FPT_H
#include "bidimensionality.h"
#include "tree_decomposition.h"

/* ================================================================
 * L5: Subexponential FPT Algorithms on Planar Graphs
 *
 * The bidimensionality meta-theorem (Demaine et al. 2005):
 *   For any minor-bidimensional problem Π on planar graphs,
 *   Π can be solved in time 2^{O(√k)} · n^{O(1)}.
 *
 * Win-win approach:
 *   If tw(G) = Ω(√k): large grid minor → answer directly
 *   If tw(G) = O(√k): DP on tree decomposition → 2^{O(tw)}·n = 2^{O(√k)}·n
 * ================================================================ */

/* ---------- FPT result descriptor ---------- */
typedef struct {
    BidimProblem problem;
    int k;                 /* parameter */
    int optimal_value;     /* solution size found */
    int* solution;         /* solution assignment */
    double running_time;   /* theoretical bound: 2^{c√k} · n */
    int used_shortcut;     /* 1 if win-win shortcut was taken */
    int tw_at_shortcut;    /* treewidth when shortcut was taken */
} PlanarFPTResult;

/* ---------- Win-win decomposition ---------- */
typedef struct {
    int treewidth;         /* computed treewidth */
    int grid_size;         /* largest known grid minor */
    int use_dp;            /* 1 → use DP (small tw), 0 → use shortcut (large tw) */
    int shortcut_answer;   /* YES=1, NO=0 (only meaningful if !use_dp) */
    int shortcut_cost;     /* optimal cost if use_dp else -1 */
} WinWinDecision;

/* ================================================================
 * Core FPT algorithms
 * ================================================================ */

/* Make win-win decision: compute treewidth and decide DP vs shortcut */
WinWinDecision* pfpt_make_decision(const Graph* g, BidimProblem p, int k);

/* Free win-win decision */
void pfpt_free_decision(WinWinDecision* dec);

/* ---------- Subexponential FPT for specific problems ---------- */

/* Planar Vertex Cover FPT: O(2^{√(2k)} · n) */
PlanarFPTResult* pfpt_vertex_cover(const Graph* g, int k);

/* Planar Dominating Set FPT: O(2^{√(3k)} · n) */
PlanarFPTResult* pfpt_dominating_set(const Graph* g, int k);

/* Planar Feedback Vertex Set FPT: O(2^{√(4k)} · n) */
PlanarFPTResult* pfpt_feedback_vertex_set(const Graph* g, int k);

/* Planar Longest Path FPT: O(2^{O(√k)} · n) */
PlanarFPTResult* pfpt_longest_path(const Graph* g, int k);

/* Planar k-Path (Alber et al. 2002): O(2^{O(√k)} · n) */
PlanarFPTResult* pfpt_k_path(const Graph* g, int k);

/* Planar Odd Cycle Transversal FPT */
PlanarFPTResult* pfpt_odd_cycle_transversal(const Graph* g, int k);

/* Planar Cycle Packing FPT */
PlanarFPTResult* pfpt_cycle_packing(const Graph* g, int k);

/* ---------- Generic bidimensional FPT solver ---------- */

/* Solve any bidimensional problem on a planar graph in 2^{O(√k)}·n time */
PlanarFPTResult* pfpt_solve_bidimensional(const Graph* g, BidimProblem p, int k);

/* Free FPT result */
void pfpt_free_result(PlanarFPTResult* result);

/* ---------- L4: Subexponential bound computations ---------- */

/* Compute the subexponential constant c for problem p:
 * This is the c in the bound 2^{c·√k}·n^{O(1)}. */
double pfpt_subexponential_constant(BidimProblem p);

/* Check if a problem is known to admit subexponential FPT on planar graphs */
int pfpt_is_subexponential_on_planar(BidimProblem p);

/* ---------- L8: Beyond planar — H-minor-free graphs ---------- */

/* Demaine-Hajiaghayi theorem: subexponential FPT on H-minor-free graphs
 * for any fixed excluded minor H. */
int pfpt_on_h_minor_free(BidimProblem p, int h_size);

/* Eppstein's subexponential bound for apex-minor-free graphs */
double pfpt_eppstein_bound(BidimProblem p, int k);

#endif