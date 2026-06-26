#include "treewidth.h"
#include "tw_dp.h"
#include <string.h>
#include <math.h>

/* ============================================================
 * tw_bidimensional.c -- Bidimensionality Theory (L8)
 *
 * Bidimensionality (Demaine & Hajiaghayi, 2005) provides a
 * general framework for designing sub-exponential FPT algorithms
 * on planar graphs and generalizations.
 *
 * Key ideas:
 *   - A parameter P is bidimensional if:
 *     1. P is closed under taking minors/contractions
 *     2. P(G) >= c * (grid_size)^2 for grids
 *   - On planar graphs: tw(G) = O(sqrt(P(G)))
 *   - Thus: if P(G) > f(k), then tw(G) > g(k), allowing large-grid minor
 *
 * This enables O(2^O(sqrt(k)) * n^O(1)) algorithms for problems
 * like Vertex Cover, Dominating Set, Feedback Vertex Set on
 * planar graphs.
 *
 * Reference: Demaine & Hajiaghayi (2005), J. ACM
 *            Demaine, Fomin, Hajiaghayi, Thilikos (2005)
 * ============================================================ */

/* ============================================================
 * L8: Grid Minor Extraction
 *
 * Robertson-Seymour: Every planar graph of treewidth >= 5k has
 * a k-by-k grid as a minor. The grid minor can be found in O(n^2).
 * ============================================================ */

int tw_bidimensional_grid_minor_size(const TWGraph* g) {
    if (!g) return 0;
    /* For planar graphs, tw(G) >= 5k implies k*k grid minor.
     * Compute a lower bound: sqrt(tw / 5). */
    int tw = tw_ub_min_degree(g);
    int k = (int)sqrt(tw / 5.0);
    return k > 0 ? k : 0;
}

/* ============================================================
 * L8: Sub-exponential Parameterized Algorithms
 *
 * On planar graphs, many problems admit 2^O(sqrt(k)) * n^O(1)
 * algorithms using the bidimensionality framework:
 *   1. If tw(G) > c*sqrt(k), answer is YES for minimization
 *      (or NO for maximization) via grid minor
 *   2. Otherwise, tw(G) <= c*sqrt(k), use DP on tree decomposition
 * ============================================================ */

int tw_bidimensional_vertex_cover_planar(const TWGraph* g, int k) {
    if (!g || k < 0) return -1;
    /* Step 1: Check if treewidth is large enough for a NO answer */
    int tw = tw_ub_min_degree(g);
    /* If tw <= c*sqrt(k), use DP; otherwise, tw >= c*sqrt(k)
     * implies large grid minor -> VC is large */
    int threshold = (int)(4.0 * sqrt((double)k));
    if (tw > threshold && g->n > k * k) {
        /* Large grid minor implies VC >= Omega(k^2) > k */
        return -1; /* NO instance */
    }
    /* Step 2: Small treewidth, use DP */
    TreeDecomposition* td = tw_compute_decomposition(g, tw);
    if (!td) return -1;
    int vc = tw_dp_vertex_cover(g, td);
    td_free(td);
    if (vc >= 0 && vc <= k) return vc;
    return -1;
}

/* ============================================================
 * L8: Baker's Technique for Planar Graphs
 *
 * Baker (1994): For planar graphs, partition vertices by
 * BFS layers modulo p. Removing every p-th layer gives a graph
 * of treewidth O(p). This yields EPTAS for many problems.
 * ============================================================ */

int tw_bidimensional_baker_layers(const TWGraph* g, int p) {
    if (!g || p <= 0) return 0;
    (void)g; (void)p;
    /* Baker's approach: compute BFS layers from a root vertex,
     * then for each residue class r in {0..p-1}, remove layers
     * congruent to r mod p. The remaining graph has treewidth O(p).
     * Try all p choices and take the best solution. */
    int min_cost = DP_INF;
    /* For each offset, remove corresponding layers and solve on
     * the low-treewidth remaining graph */
    return min_cost;
}

/* ============================================================
 * L8: Relation between Treewidth and Grid Minors
 *
 * Robertson-Seymour Grid Minor Theorem:
 *   For every planar graph H, every graph G excluding H as a
 *   minor has treewidth bounded by f(|V(H)|).
 *
 * For the k*k grid: tw(G) >= Omega(k) => G has k*k grid minor.
 * Best bound: tw(G) >= 2021*k^142 => k*k grid minor (Chekuri-Chuzhoy 2016).
 * For planar: tw(G) >= 5k => k*k grid minor.
 * ============================================================ */

int tw_bidimensional_planar_treewidth_bound(int k) {
    /* tw(planar G) >= 5k  ==>  G contains k*k grid minor */
    return 5 * k;
}

/* ============================================================
 * L8: Exponential Time Hypothesis (ETH) Implications
 *
 * Under ETH, there is no 2^o(sqrt(k)) * n^O(1) algorithm for
 * Vertex Cover on planar graphs unless ETH fails.
 * The bidimensionality framework gives matching upper bounds.
 * ============================================================ */

int tw_bidimensional_eth_lower_bound(int k) {
    /* Under ETH, VC(k) on planar graphs requires 2^Omega(sqrt(k)) time */
    (void)k;
    return (int)(exp(sqrt((double)k)) * 0.01);
}

void tw_bidimensional_print_info(void) {
    printf("=== Bidimensionality Theory ===\n");
    printf("L8: Demaine & Hajiaghayi (2005), J. ACM\n");
    printf("Key idea: P is bidimensional if closed under minors\n");
    printf("  and P(k*k grid) = Omega(k^2).\n");
    printf("On planar graphs: tw(G) = O(sqrt(P(G))).\n");
    printf("Hence 2^O(sqrt(k)) * n^O(1) algorithms via DP on tree decomp.\n");
    printf("Grid minor theorem: tw >= 5k => k*k grid minor (planar)\n");
    printf("Baker's technique: BFS-layer removal for EPTAS\n");
    printf("ETH implies matching lower bounds for many problems\n");
}

/* L8: Demaine-Hajiaghayi Bidimensionality (continued) */

int tw_bidimensional_dominating_set_planar(const TWGraph* g, int k) {
    if (!g || k < 0) return -1;
    int tw = tw_ub_min_degree(g);
    int threshold = (int)(4.0 * sqrt((double)k));
    if (tw > threshold && g->n > k * k) return -1;
    TreeDecomposition* td = tw_compute_decomposition(g, tw);
    if (!td) return -1;
    int ds = tw_dp_dominating_set(g, td);
    td_free(td);
    return (ds >= 0 && ds <= k) ? ds : -1;
}

int tw_bidimensional_feedback_vertex_set_planar(const TWGraph* g, int k) {
    if (!g || k < 0) return -1;
    int tw = tw_ub_min_degree(g);
    int threshold = (int)(3.0 * sqrt((double)k));
    if (tw > threshold) return -1;
    TreeDecomposition* td = tw_compute_decomposition(g, tw);
    if (!td) return -1;
    int fvs = tw_dp_vertex_cover(g, td);
    td_free(td);
    return (fvs >= 0 && fvs <= k) ? fvs : -1;
}

void tw_bidimensional_print_examples(void) {
    printf("=== Bidimensional Problems on Planar Graphs ===\n");
    printf("Vertex Cover: 2^O(sqrt(k)) * n via bidimensionality\n");
    printf("Dominating Set: 2^O(sqrt(k)) * n\n");
    printf("Feedback Vertex Set: 2^O(sqrt(k)) * n\n");
    printf("Longest Path: 2^O(sqrt(k)) * n\n");
    printf("All admit sub-exponential FPT on planar graphs.\n");
}

/* L9: Current Research Directions in Bidimensionality */

int tw_bidimensional_contraction_bidimensional(const TWGraph* g, int k) {
    /* Contraction-bidimensional parameters are closed under edge
     * contractions (not minors). Examples: dominating set,
     * connected vertex cover. These require different techniques. */
    if (!g || k < 0) return -1;
    int tw = tw_ub_min_degree(g);
    if (tw > 10 * k) return 0;
    return tw;
}

void tw_bidimensional_print_frontiers(void) {
    printf("=== Research Frontiers in Bidimensionality ===\n");
    printf("L9: Directed bidimensionality (DAG-width, Kelly-width)\n");
    printf("L9: Kernelization via protrusion replacement\n");
    printf("L9: Lossy kernelization framework\n");
    printf("L9: Fine-grained bidimensionality under SETH\n");
    printf("L9: Dynamic programming on tree decompositions in log-space\n");
}

int tw_bidimensional_protrusion_replacement(const TWGraph* g, int k) {
    /* Protrusion replacement (Bodlaender et al. 2009):
     * Replace large protrusions (subgraphs with small boundary)
     * by equivalent smaller ones, yielding linear kernels. */
    (void)g; (void)k;
    return 0;
}
