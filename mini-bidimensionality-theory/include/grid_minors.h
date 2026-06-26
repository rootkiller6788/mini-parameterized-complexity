#ifndef GRID_MINORS_H
#define GRID_MINORS_H
#include "bidimensionality.h"

/* ================================================================
 * L4: Grid Minor Theorem — Robertson & Seymour (1986–2004)
 *
 * Every planar graph of treewidth Ω(k) contains a k×k grid as a minor.
 * Bidimensionality relies on this: large treewidth → large grid minor
 * → large parameter value → answer NO (or YES for maximization).
 *
 * The Excluded Grid Theorem (general graphs):
 *   tw(G) ≥ f(k) ⇒ G contains a k×k grid minor
 *   where f(k) = 2^{O(k^5)} (Chekuri & Chuzhoy, 2014).
 *   For planar graphs: f(k) = 9k/2 (Robertson, Seymour, Thomas 1994).
 * ================================================================ */

/* ---------- Grid minor containment data ---------- */
typedef struct {
    int grid_size;         /* k: the grid is k×k */
    int is_found;          /* 1 if a k×k grid minor exists */
    int n_branch_sets;     /* number of branch sets (k*k vertices of the grid) */
    int** branch_sets;     /* branch_sets[i] = vertices in G mapped to grid vertex i */
    int* branch_set_sizes;  /* size of each branch set */
} GridMinorModel;

/* ---------- Treewidth-Grid relationship ---------- */

/* Compute the treewidth lower bound implied by a k×k grid minor
 * A k×k grid has treewidth k. So if G has a k×k grid minor, tw(G) ≥ k. */
int gmt_grid_to_tw_lower_bound(int grid_size);

/* Compute the grid size lower bound from treewidth (planar graphs).
 * Robertson-Seymour-Thomas: tw ≥ 5k ⇒ G contains k×k grid minor. */
int gmt_tw_to_grid_lower_bound(int tw);

/* The exact treewidth of a k×k grid */
int gmt_grid_treewidth(int k);

/* ---------- Grid minor detection (L5: Algorithms) ---------- */

/* Attempt to find a k×k grid minor in graph G.
 * Uses branch decomposition approach for planar graphs. */
GridMinorModel* gmt_find_grid_minor(const Graph* g, int k);

/* Free grid minor model */
void gmt_free_model(GridMinorModel* model);

/* Check if G contains a k×k grid as a minor (heuristic for planar graphs) */
int gmt_contains_grid_minor(const Graph* g, int k);

/* ---------- Wall graph operations (L3) ---------- */

/* The maximum grid minor contained in an h×w wall */
int gmt_wall_max_grid_minor(int h, int w);

/* Minimum wall dimensions needed to contain a k×k grid minor */
void gmt_grid_to_wall_min_dims(int k, int* h_out, int* w_out);

/* ---------- Bidimensionality win-win bounds (L4) ---------- */

/* For vertex cover on planar graphs:
 * If tw(G) ≥ 2√(2k), then VC(G) > k (because a √(2k)×√(2k) grid minor
 * requires ≥ k vertices in any vertex cover). */
int gmt_vc_win_win_threshold(int k);

/* For dominating set: if tw ≥ c√k, then DS(G) > k */
int gmt_ds_win_win_threshold(int k);

/* For feedback vertex set: if tw ≥ c√k, then FVS(G) > k */
int gmt_fvs_win_win_threshold(int k);

/* For longest path: if tw ≥ c·k, then LP(G) > k */
int gmt_lp_win_win_threshold(int k);

/* Generic win-win threshold for a given bidimensional problem */
int gmt_win_win_threshold(BidimProblem p, int k);

/* ---------- Excluded Grid Theorem data (L8: Advanced) ---------- */

/* Chekuri-Chuzhoy (2014, 2018) polynomial bound:
 * tw(G) ≥ k^{100} ⇒ G contains a k×k grid minor.
 * The exponent has been improved over time. */
double gmt_chekuri_chuzhoy_bound(int k);

/* For H-minor-free graphs (Demaine, Hajiaghayi 2005):
 * tw(G) ≥ f(|H|)·k ⇒ G contains a k×k grid minor */
int gmt_h_minor_free_tw_bound(int h_size, int k);

/* ---------- Lower bound computations for specific problems ---------- */

/* Vertex cover number of a k×k grid = ceil(k²/2) */
int gmt_grid_vc(int k);

/* Domination number of a k×k grid ≈ k²/5 (exact bounds known) */
int gmt_grid_ds(int k);

/* FVS number of a k×k grid ≈ k²/4 */
int gmt_grid_fvs(int k);

/* Longest path length in a k×k grid = k²-1 (Hamiltonian path) */
int gmt_grid_lp(int k);

/* Odd cycle transversal of a k×k grid */
int gmt_grid_oct(int k);

#endif