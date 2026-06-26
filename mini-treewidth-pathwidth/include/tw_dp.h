#ifndef TW_DP_H
#define TW_DP_H

#include "treewidth.h"
#include "pathwidth.h"
#include <stdbool.h>

/* ==============================================================
 * Dynamic Programming on Tree Decompositions
 *
 * Reference: Bodlaender & Koster (2008), "Combinatorial Optimization
 *            on Graphs of Bounded Treewidth"
 *            Niedermeier (2006), "Invitation to Fixed-Parameter Algorithms"
 *            Cygan et al. (2015), "Parameterized Algorithms"
 *
 * Key insight (Courcelle, 1990): Every graph property expressible
 * in MSO2 logic can be decided in O(f(tw) * n) time on graphs of
 * bounded treewidth.
 * ============================================================== */

/* Three-state encoding for dominating set DP */
#define TW_STATE_WHITE 0
#define TW_STATE_GRAY  1
#define TW_STATE_BLACK 2

typedef enum {
    DP_MINIMIZE,
    DP_MAXIMIZE,
    DP_EXISTS,
    DP_COUNT
} DPObjective;

typedef struct {
    DPObjective objective;
    int optimal_value;
    int* witness;
    int witness_size;
} DPResult;

/* === Vertex Cover DP (L5) === */
int tw_dp_vertex_cover(const TWGraph* g, const TreeDecomposition* td);
DPResult* tw_dp_vertex_cover_witness(const TWGraph* g, const TreeDecomposition* td);

/* === Independent Set DP (L5) === */
int tw_dp_independent_set(const TWGraph* g, const TreeDecomposition* td);
DPResult* tw_dp_independent_set_witness(const TWGraph* g, const TreeDecomposition* td);

/* === Dominating Set DP, 3-state model (L5) === */
int tw_dp_dominating_set(const TWGraph* g, const TreeDecomposition* td);
DPResult* tw_dp_dominating_set_witness(const TWGraph* g, const TreeDecomposition* td);

/* === 3-Coloring DP (L5) === */
bool tw_dp_3coloring(const TWGraph* g, const TreeDecomposition* td);
DPResult* tw_dp_3coloring_witness(const TWGraph* g, const TreeDecomposition* td);

/* === Hamiltonian Path DP (L5) === */
bool tw_dp_hamiltonian_path(const TWGraph* g, const TreeDecomposition* td);

/* === Maximum Cut DP (L5) === */
int tw_dp_max_cut(const TWGraph* g, const TreeDecomposition* td);

/* === DP Table Management (L3) === */
int* dp_table_create(int bag_size, DPObjective obj);
void dp_table_free(int* table, int bag_size);

#define DP_INF 1000000000
#define DP_NEG_INF (-1000000000)

/* === DP Utilities (L3) === */
int tw_bag_edges(const TWGraph* g, const int* bag, int bag_size,
                 int* edge_u, int* edge_v, int max_edges);
bool tw_bag_is_vertex_cover(const TWGraph* g, const int* bag,
                            int bag_size, int mask);
bool tw_bag_is_independent_set(const TWGraph* g, const int* bag,
                               int bag_size, int mask);
int tw_mask_popcount(int mask);

/* === DP Result Management === */
DPResult* dp_result_create(DPObjective obj);
void dp_result_free(DPResult* res);
void dp_result_print(const DPResult* res);

/* === Pathwidth DP wrappers === */
int pw_dp_vertex_cover(const TWGraph* g, const PathDecomposition* pd);
int pw_dp_independent_set(const TWGraph* g, const PathDecomposition* pd);

void tw_dp_print_info(void);

#endif /* TW_DP_H */
