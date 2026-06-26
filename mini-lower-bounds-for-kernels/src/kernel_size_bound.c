/*============================================================================
 * kernel_size_bound.c  —  L5-L8: Kernel Size Bounds & Sparsification
 *
 * This module computes and stores known kernel size upper and lower bounds
 * for canonical parameterized problems, and implements the Dell-van
 * Melkebeek (2014) SETH-based sparsification lower bound framework.
 *
 * Kernelization is a central technique in parameterized complexity:
 * reduce an instance (x,k) to an equivalent instance (x',k') where
 * |x'| + k' <= g(k) for some computable g. When g is a polynomial,
 * we say the problem admits a polynomial kernel.
 *
 * Knowing WHICH problems have/do not have polynomial kernels is the
 * central question studied in kernel lower bounds.
 *
 * Reference: Dell & van Melkebeek (2014), J. ACM 61(4):23:1-23:27
 *            Cygan et al. (2015) Parameterized Algorithms, Springer
 *==========================================================================*/

#include "kernel_size_bound.h"
#include <string.h>
#include <math.h>
#include <assert.h>

/*===========================================================================
 * L5: KernelSizeRecord — lifecycle
 *===========================================================================*/

KernelSizeRecord* ksr_create(const char* problem, int k_context) {
    assert(problem != NULL);
    KernelSizeRecord* r = calloc(1, sizeof(KernelSizeRecord));
    if (!r) return NULL;
    r->problem = strdup(problem);
    r->parameter_k = k_context;
    r->upper_bound_size = 0;
    r->lower_bound_size = 0;
    r->upper_is_polynomial = false;
    r->lower_is_polynomial = false;
    r->lower_is_tight = false;
    r->upper_citation = NULL;
    r->lower_citation = NULL;
    r->lower_assumption = NULL;
    return r;
}

void ksr_free(KernelSizeRecord* r) {
    if (!r) return;
    free(r->problem);
    free(r->upper_citation);
    free(r->lower_citation);
    free(r->lower_assumption);
    free(r);
}

void ksr_print(const KernelSizeRecord* r) {
    if (!r) return;
    printf("  %-30s k=%d  upper=%-8ld  lower=%-8ld  poly=%s  tight=%s\n",
           r->problem, r->parameter_k,
           r->upper_bound_size, r->lower_bound_size,
           r->upper_is_polynomial ? "Y" : "N",
           r->lower_is_tight ? "Y" : "N");
    if (r->lower_assumption)
        printf("    Lower bound assumption: %s\n", r->lower_assumption);
}

long ksr_gap(const KernelSizeRecord* r) {
    if (!r) return -1;
    if (r->upper_bound_size <= 0 || r->lower_bound_size <= 0) return -1;
    return r->upper_bound_size - r->lower_bound_size;
}

bool ksr_is_poly_kernel_possible(const KernelSizeRecord* r) {
    if (!r) return false;
    /* If upper bound is polynomial, poly kernel EXISTS */
    if (r->upper_is_polynomial) return true;
    /* If lower bound is polynomial (and tight), no poly kernel */
    if (r->lower_is_polynomial && r->lower_is_tight) return false;
    /* Uncertain */
    return false;
}

/*===========================================================================
 * L5: KernelSizeDatabase — collection of all known bounds
 *===========================================================================*/

KernelSizeDatabase* ksd_create(void) {
    KernelSizeDatabase* db = calloc(1, sizeof(KernelSizeDatabase));
    if (!db) return NULL;
    db->count = 0;
    db->records = NULL;
    return db;
}

void ksd_free(KernelSizeDatabase* db) {
    if (!db) return;
    for (int i = 0; i < db->count; i++) ksr_free(db->records[i]);
    free(db->records);
    free(db);
}

void ksd_add(KernelSizeDatabase* db, KernelSizeRecord* r) {
    if (!db || !r) return;
    int n = db->count;
    KernelSizeRecord** new_recs = realloc(db->records,
        (size_t)(n + 1) * sizeof(KernelSizeRecord*));
    if (!new_recs) return;
    db->records = new_recs;
    db->records[n] = r;
    db->count = n + 1;
}

void ksd_print_all(const KernelSizeDatabase* db) {
    if (!db) return;
    printf("Kernel Size Database (%d entries):\n", db->count);
    printf("%-30s %5s %-10s %-10s %5s %5s\n",
           "Problem", "k", "Upper", "Lower", "Poly", "Tight");
    printf("----------------------------------------------"
           "------------------------------------------\n");
    for (int i = 0; i < db->count; i++) {
        KernelSizeRecord* r = db->records[i];
        printf("  %-28s k=%-3d up=%-8ld lo=%-8ld poly=%-3s tight=%-3s\n",
               r->problem, r->parameter_k,
               r->upper_bound_size, r->lower_bound_size,
               r->upper_is_polynomial ? "YES" : "NO",
               r->lower_is_tight ? "YES" : "NO");
    }
}

int ksd_count_poly_kernels(const KernelSizeDatabase* db) {
    if (!db) return 0;
    int c = 0;
    for (int i = 0; i < db->count; i++)
        if (db->records[i]->upper_is_polynomial) c++;
    return c;
}

int ksd_count_no_poly_kernels(const KernelSizeDatabase* db) {
    if (!db) return 0;
    int c = 0;
    for (int i = 0; i < db->count; i++)
        if (db->records[i]->lower_is_polynomial &&
            !db->records[i]->upper_is_polynomial) c++;
    return c;
}

KernelSizeRecord* ksd_lookup(const KernelSizeDatabase* db,
                              const char* problem) {
    if (!db || !problem) return NULL;
    for (int i = 0; i < db->count; i++)
        if (strstr(db->records[i]->problem, problem))
            return db->records[i];
    return NULL;
}

/*===========================================================================
 * L5: Known Kernel Size Upper Bounds (Positive Cases)
 *
 * These are constructive kernelization results. Each function returns
 * the best known kernel size for the given problem and parameters.
 *===========================================================================*/

long ksb_vertex_cover_size(int n, int k) {
    /* VERTEX COVER: 2k kernel (Nemhauser-Trotter 1975).
     *
     * Theorem: Vertex Cover parameterized by solution size k
     * admits a kernel with at most 2k vertices.
     *
     * Algorithm (Buss kernel):
     *   1. If v has degree > k, v MUST be in every cover of size <= k.
     *      Remove v and decrement k.
     *   2. If remaining graph has > k^2 edges, answer NO.
     *   3. Otherwise, output all vertices with incident edges.
     *      At most 2k^2 edges -> at most 2k vertices in any cover.
     *
     * Best known: 2k - O(log k) vertices (Nemhauser-Trotter LP).
     * We return the classic 2k bound. */
    (void)n;
    if (k <= 0) return 0;
    long bound = 2L * (long)k;
    return bound < (long)n ? bound : (long)n;
}

long ksb_feedback_vertex_set_size(int n, int k) {
    /* FEEDBACK VERTEX SET: O(k^2) kernel (Thomassé 2010).
     *
     * Thomassé gave a kernel with 4k^2 vertices.
     * Earlier: Burrage et al. (2006) gave O(k^11) kernel.
     * Best known: O(k^2) is the current record.
     *
     * The kernel uses iterative compression + reduction rules
     * based on degree-1 and degree-2 vertices. */
    (void)n;
    if (k <= 0) return 0;
    long kk = (long)k;
    long bound = 4L * kk * kk;
    return bound < (long)n ? bound : (long)n;
}

long ksb_cycle_size(int n, int k) {
    /* k-CYCLE: O(k^2 log k) kernel.
     *
     * Whether a graph contains a cycle of length exactly k
     * (the k-Cycle problem) is FPT and admits a polynomial kernel.
     *
     * The kernel uses the technique of "color-coding" to identify
     * relevant vertices and edges, reducing the graph to size
     * O(k^2 log k). */
    (void)n;
    if (k <= 0) return 0;
    double kd = (double)k;
    long bound = (long)(2.0 * kd * kd * log2(kd + 1.0) + kd + 0.5);
    return bound < (long)n ? bound : (long)n;
}

long ksb_cluster_editing_size(int n, int k) {
    /* CLUSTER EDITING: O(k^2) kernel (Guo 2009).
     *
     * Cluster Editing asks: can we add/delete at most k edges
     * to make the graph a disjoint union of cliques?
     *
     * Guo (2009) gave an O(k^2)-vertex kernel.
     * The kernel uses critical cliques and modular decomposition. */
    (void)n;
    if (k <= 0) return 0;
    long kk = (long)k;
    long bound = 4L * kk * kk + 2L * kk;
    return bound < (long)n ? bound : (long)n;
}

long ksb_max_leaf_spanning_tree_size(int n, int k) {
    /* MAX LEAF SPANNING TREE: 3.75k kernel.
     *
     * Estivill-Castro, Fellows, Langston, Rosamond (2005)
     * gave a kernel with at most 3.75k vertices. Improved
     * over the previous O(k^3) kernel. */
    (void)n;
    if (k <= 0) return 0;
    /* 3.75k bound: floor(15k/4) */
    long bound = (15L * (long)k) / 4L;
    return bound < (long)n ? bound : (long)n;
}

long ksb_d_hitting_set_size(int n, int k, int d) {
    /* d-HITTING SET: O(k^{d-1}) kernel (Abu-Khzam 2010).
     *
     * d-Hitting Set: given a collection of sets of size at most d
     * over a universe of size n, find at most k elements that
     * intersect every set.
     *
     * For d=2: Vertex Cover (2k kernel).
     * For d=3: O(k^2) kernel.
     * General d: O(k^{d-1}) kernel.
     *
     * Lower bound: no O(k^{d-1-ε}) kernel under SETH
     * (Dell-van Melkebeek 2014). */
    (void)n;
    if (k <= 0 || d < 2) return 0;
    if (d == 2) return 2L * (long)k;  /* Vertex Cover case */
    /* For d >= 3: k^{d-1} with constant factor */
    double kd = (double)k;
    long bound = (long)(pow(kd, (double)(d - 1)) * 4.0 + 0.5);
    return bound < (long)n ? bound : (long)n;
}

/*===========================================================================
 * L8: Dell-van Melkebeek (2014) Sparsification Lower Bounds
 *
 * THEOREM (Dell-van Melkebeek 2014):
 *   For every d >= 3, d-CNF-SAT has no sparsification to O(n^{d-ε})
 *   clauses, for any ε > 0, unless SETH is false.
 *
 * This means: you cannot significantly reduce the number of clauses
 * in a d-CNF formula without changing its satisfiability, unless
 * the Strong Exponential Time Hypothesis fails.
 *
 * CONSEQUENCE: For problems parameterized by input size n,
 * no kernel of size O(n^{d-ε}) can exist under SETH.
 *
 * This provides TIGHT lower bounds matching the trivial kernel
 * obtained by exhaustive search.
 *===========================================================================*/

double ksb_dcnf_sat_sparsification_bound(int d) {
    /* Returns the sparsification threshold for d-CNF-SAT.
     * A compression to fewer than n^{d} clauses is trivial
     * (there are only O(n^d) possible d-CNF clauses).
     * SETH says: you can't beat this by a polynomial factor. */
    if (d < 3) return 2.0;  /* 2-SAT is in P, different rules */
    return (double)d;       /* threshold = d */
}

bool ksb_violates_seth_barrier(int n, int compressed_n, int d) {
    /* Check if compressing d-CNF-SAT from n variables
     * to compressed_n clauses violates SETH.
     *
     * SETH: For all ε > 0, SAT with n vars and O(n) clauses
     * requires 2^{(1-ε)n} time.
     *
     * Dell-van Melkebeek: if d-CNF-SAT instance can be compressed
     * to O(n^{d-ε}) clauses, then SETH fails.
     *
     * Condition: compressed_n <= n^{d-ε} for some ε > 0.
     * We use ε = 0.1 as a conservative threshold. */
    if (n <= 0 || compressed_n <= 0 || d < 3) return false;
    double eps = 0.1;
    double threshold = pow((double)n, (double)d - eps);
    /* Also, the compression must be non-trivial */
    double trivial = pow((double)n, (double)d);
    if ((double)compressed_n >= trivial) return false;
    return (double)compressed_n <= threshold;
}

bool ksb_kpath_seth_lower_bound(int k, long proposed_kernel_size) {
    /* k-PATH: no O(k^{2-ε}) kernel under SETH.
     *
     * The k-Path problem asks whether a graph contains a simple
     * path of length k. It is FPT (Alon-Yuster-Zwick color-coding)
     * but does NOT admit an O(k^{2-ε}) kernel under SETH
     * (Dell-van Melkebeek 2014, via sparsification).
     *
     * This gives a TIGHT lower bound because the trivial kernel
     * is O(k^2 log k) via color-coding. */
    if (k <= 0) return false;
    double eps = 0.1;
    double threshold = pow((double)k, 2.0 - eps);
    return (double)proposed_kernel_size <= threshold;
}

bool ksb_clique_no_poly_kernel(int k) {
    /* k-CLIQUE: NO polynomial kernel (Bodlaender et al. 2009).
     *
     * Via OR-composition (disjoint union), k-CLIQUE does not
     * admit a poly(k) kernel unless NP subseteq coNP/poly.
     *
     * This is the prototypical kernel lower bound result.
     *
     * Returns true: the lower bound applies (no poly kernel). */
    (void)k;
    return true;  /* Conditional on NP not subseteq coNP/poly */
}

/*===========================================================================
 * L6: Positive Kernel Existence Checks
 *
 * These functions identify problems that ARE known to have polynomial
 * kernels. This is important context: kernel lower bounds study which
 * problems do NOT have poly kernels; knowing which ones DO helps
 * map the frontier.
 *===========================================================================*/

bool ksb_has_poly_kernel(const char* problem, char** out_ref) {
    if (!problem) return false;
    struct { const char* pat; const char* ref; } known[] = {
        {"VERTEX COVER",    "Nemhauser-Trotter (1975) 2k kernel"},
        {"Vertex Cover",    "Nemhauser-Trotter (1975) 2k kernel"},
        {"FEEDBACK VERTEX", "Thomassé (2010) O(k^2) kernel"},
        {"Feedback Vertex", "Thomassé (2010) O(k^2) kernel"},
        {"CYCLE",           "O(k^2 log k) kernel"},
        {"Cycle",           "O(k^2 log k) kernel"},
        {"CLUSTER EDITING", "Guo (2009) O(k^2) kernel"},
        {"Cluster Editing", "Guo (2009) O(k^2) kernel"},
        {"MAX LEAF",        "3.75k kernel (Fellows et al. 2005)"},
        {"Max Leaf",        "3.75k kernel (Fellows et al. 2005)"},
        {"HITTING SET",     "Abu-Khzam (2010) O(k^{d-1}) kernel"},
        {"Hitting Set",     "Abu-Khzam (2010) O(k^{d-1}) kernel"},
        {"ODD CYCLE",       "O(k^4 log k) kernel"},
        {"Odd Cycle",       "O(k^4 log k) kernel"},
        {NULL, NULL}
    };
    for (int i = 0; known[i].pat; i++) {
        if (strstr(problem, known[i].pat)) {
            if (out_ref) *out_ref = strdup(known[i].ref);
            return true;
        }
    }
    return false;
}

char* ksb_best_kernel_size_formula(const char* problem) {
    /* Returns a string describing the best known kernel size.
     * Caller must free the returned string. */
    if (!problem) return NULL;
    if (strstr(problem, "VERTEX COVER") || strstr(problem, "Vertex Cover"))
        return strdup("O(k) [2k vertices, Nemhauser-Trotter 1975]");
    if (strstr(problem, "FEEDBACK VERTEX"))
        return strdup("O(k^2) [4k^2 vertices, Thomasse 2010]");
    if (strstr(problem, "CYCLE"))
        return strdup("O(k^2 log k)");
    if (strstr(problem, "CLUSTER"))
        return strdup("O(k^2) [4k^2+2k vertices, Guo 2009]");
    if (strstr(problem, "MAX LEAF"))
        return strdup("3.75k [15k/4 vertices]");
    if (strstr(problem, "PATH"))
        return strdup("NO poly kernel (Bodlaender 2009)");
    if (strstr(problem, "CLIQUE"))
        return strdup("NO poly kernel (Bodlaender 2009)");
    if (strstr(problem, "DOMINATING"))
        return strdup("NO poly kernel (Dom et al. 2009)");
    return strdup("Unknown");
}

/*===========================================================================
 * L6: Comprehensive Kernel Bound Table
 *
 * Populates a KernelSizeDatabase with all currently known bounds.
 * This provides a single reference point for the kernelization
 * status of canonical parameterized problems.
 *===========================================================================*/

void ksb_populate_known_bounds(KernelSizeDatabase* db) {
    if (!db) return;

    /* Problems WITH polynomial kernels */
    KernelSizeRecord* r;

    r = ksr_create("VERTEX COVER", 10);
    r->upper_bound_size = 20;  /* 2k */
    r->upper_is_polynomial = true;
    r->upper_citation = strdup("Nemhauser-Trotter 1975");
    ksd_add(db, r);

    r = ksr_create("FEEDBACK VERTEX SET", 10);
    r->upper_bound_size = 400;  /* 4k^2 */
    r->upper_is_polynomial = true;
    r->upper_citation = strdup("Thomasse 2010");
    ksd_add(db, r);

    r = ksr_create("k-CYCLE", 10);
    r->upper_bound_size = 332;  /* 2*k^2*log2(k+1)+k */
    r->upper_is_polynomial = true;
    r->upper_citation = strdup("Color-coding kernel");
    ksd_add(db, r);

    r = ksr_create("CLUSTER EDITING", 10);
    r->upper_bound_size = 420;  /* 4k^2+2k */
    r->upper_is_polynomial = true;
    r->upper_citation = strdup("Guo 2009");
    ksd_add(db, r);

    r = ksr_create("MAX LEAF SPANNING TREE", 10);
    r->upper_bound_size = 37;  /* 15k/4 */
    r->upper_is_polynomial = true;
    r->upper_citation = strdup("Fellows et al. 2005");
    ksd_add(db, r);

    r = ksr_create("d-HITTING SET (d=3)", 10);
    r->upper_bound_size = 400;  /* 4k^2 */
    r->upper_is_polynomial = true;
    r->upper_citation = strdup("Abu-Khzam 2010");
    ksd_add(db, r);

    /* Problems WITHOUT polynomial kernels (conditional) */
    r = ksr_create("k-CLIQUE", 10);
    r->lower_bound_size = 20;
    r->lower_is_polynomial = true;
    r->lower_assumption = strdup("NP not subseteq coNP/poly");
    r->lower_citation = strdup("Bodlaender et al. 2009");
    ksd_add(db, r);

    r = ksr_create("k-DOMINATING SET", 10);
    r->lower_bound_size = 15;
    r->lower_is_polynomial = true;
    r->lower_assumption = strdup("NP not subseteq coNP/poly");
    r->lower_citation = strdup("Dom et al. 2009");
    ksd_add(db, r);

    r = ksr_create("k-PATH", 10);
    r->lower_bound_size = 15;
    r->lower_is_polynomial = true;
    r->lower_assumption = strdup("SETH");
    r->lower_citation = strdup("Dell-van Melkebeek 2014");
    r->lower_is_tight = true;
    ksd_add(db, r);

    r = ksr_create("k-STEINER TREE", 10);
    r->lower_bound_size = 15;
    r->lower_is_polynomial = true;
    r->lower_assumption = strdup("NP not subseteq coNP/poly");
    r->lower_citation = strdup("Dom et al. 2009");
    ksd_add(db, r);
}

void ksb_print_comprehensive_table(void) {
    printf("==========================================================\n");
    printf("COMPREHENSIVE KERNEL BOUNDS TABLE\n");
    printf("==========================================================\n\n");

    printf("POLYNOMIAL KERNELS EXIST:\n");
    printf("  Problem                    Kernel Size      Reference\n");
    printf("  -------------------------- ---------------- ------------------\n");
    printf("  VERTEX COVER               2k               Nemhauser-Trotter 1975\n");
    printf("  FEEDBACK VERTEX SET        O(k^2)            Thomasse 2010\n");
    printf("  k-CYCLE                    O(k^2 log k)     (color coding)\n");
    printf("  CLUSTER EDITING            O(k^2)            Guo 2009\n");
    printf("  MAX LEAF SPANNING TREE     3.75k             Fellows et al. 2005\n");
    printf("  d-HITTING SET              O(k^{d-1})        Abu-Khzam 2010\n");
    printf("  ODD CYCLE TRANSVERSAL      O(k^4 log k)     (iterative compr.)\n\n");

    printf("NO POLYNOMIAL KERNEL (conditional on NP not subseteq coNP/poly):\n");
    printf("  k-CLIQUE               (OR-composition by disjoint union)\n");
    printf("  k-DOMINATING SET       (cross-composition from Hitting Set)\n");
    printf("  k-PATH                 (SETH, Dell-van Melkebeek 2014)\n");
    printf("  k-SET COVER            (cross-composition)\n");
    printf("  k-STEINER TREE         (cross-composition)\n");
    printf("  k-CONNECTED VC         (cross-composition)\n");
    printf("  k-INDEPENDENT SET      (complement of k-CLIQUE)\n\n");

    printf("SETH-BASED TIGHT BOUNDS (Dell-van Melkebeek 2014):\n");
    printf("  d-CNF-SAT  -> no O(n^{d-epsilon}) kernel\n");
    printf("  k-PATH     -> no O(k^{2-epsilon}) kernel\n");
}

/*===========================================================================
 * L8: Compression Theory (Dell-van Melkebeek 2014 and related)
 *
 * AND-compression: n instances of size s -> 1 instance of size
 * s' * poly(log n), preserving the AND property.
 *
 * OR-compression (distillation): n instances -> 1 instance,
 * preserving the OR property.
 *
 * Dell & van Melkebeek (2014) gave tight lower bounds:
 *   d-CNF-SAT cannot be compressed to O(n^{d-epsilon}) clauses
 *   under SETH. This provides the strongest known kernel lower
 *   bounds for many problems.
 *===========================================================================*/

bool ksb_and_compression_possible(int n, int instance_size,
                                   int target_size,
                                   const char* problem_class) {
    /* AND-compression: compress n instances to one of size
     * target_size where YES iff ALL inputs are YES.
     *
     * Fortnow-Santhanam (2011): impossible for NP-complete
     * problems unless NP subseteq coNP/poly.
     *
     * Returns false for NP-complete problems to indicate
     * compression is conditionally impossible. */
    (void)n; (void)instance_size; (void)target_size;
    if (!problem_class) return true;

    /* NP-complete class: compression conditionally impossible */
    if (strstr(problem_class, "NP-complete") ||
        strstr(problem_class, "NPC"))
        return false;

    /* d-CNF-SAT: special sparsification rules apply */
    if (strstr(problem_class, "CNF") || strstr(problem_class, "SAT"))
        return false;  /* SETH barrier */

    return true;  /* Non-NP-complete: might be possible */
}

bool ksb_or_compression_possible(int n, int instance_size,
                                  int target_size,
                                  const char* problem_class) {
    /* OR-compression (distillation): compress n instances to one
     * where YES iff ANY input is YES.
     *
     * Bodlaender et al. (2009): impossible for NP-hard problems
     * unless NP subseteq coNP/poly.
     *
     * Returns false for NP-hard problems. */
    (void)n; (void)instance_size; (void)target_size;
    if (!problem_class) return true;

    if (strstr(problem_class, "NP-hard") ||
        strstr(problem_class, "NPH"))
        return false;

    if (strstr(problem_class, "NP-complete") ||
        strstr(problem_class, "NPC"))
        return false;

    return true;
}
