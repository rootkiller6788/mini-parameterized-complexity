#ifndef TW_BIDIMENSIONAL_H
#define TW_BIDIMENSIONAL_H

#include "treewidth.h"

/* ==============================================================
 * Bidimensionality Theory (L8)
 * Demaine & Hajiaghayi (2005)
 * ============================================================== */

int tw_bidimensional_grid_minor_size(const TWGraph* g);
int tw_bidimensional_vertex_cover_planar(const TWGraph* g, int k);
int tw_bidimensional_dominating_set_planar(const TWGraph* g, int k);
int tw_bidimensional_feedback_vertex_set_planar(const TWGraph* g, int k);
int tw_bidimensional_baker_layers(const TWGraph* g, int p);
int tw_bidimensional_planar_treewidth_bound(int k);
int tw_bidimensional_eth_lower_bound(int k);
int tw_bidimensional_contraction_bidimensional(const TWGraph* g, int k);
int tw_bidimensional_protrusion_replacement(const TWGraph* g, int k);
void tw_bidimensional_print_info(void);
void tw_bidimensional_print_examples(void);
void tw_bidimensional_print_frontiers(void);

#endif /* TW_BIDIMENSIONAL_H */
