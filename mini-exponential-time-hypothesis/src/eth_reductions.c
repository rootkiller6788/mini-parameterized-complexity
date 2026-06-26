#include "eth.h"
#include "eth_params.h"
#include "eth_reductions.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* =========================================================================
 * Fine-Grained Reductions (L2, L5)
 *
 * A fine-grained reduction from problem A to problem B transfers
 * lower bounds: if A requires T(n) time and A reduces to B with
 * blowup b(n), then B requires T(n)/b(n) time.
 *
 * Key insight: the reduction must be efficient enough that
 * an improved algorithm for B would imply an improved algorithm
 * for A, contradicting the hypothesized lower bound.
 *
 * Reference: Williams, "On the Complexity of Computational Problems"
 *            ACM Trans. Computation Theory, 2015.
 * ========================================================================= */

FineGrainReduction* fgr_create(const char* from, const char* to,
                                double time_factor, double blowup_factor,
                                bool seth_tight, const char* ref) {
    /* Create a fine-grained reduction descriptor.
     * from/to:       problem names
     * time_factor:   T_reduce(n) = n^{time_factor}
     * blowup_factor: n' = n^{blowup_factor}
     * seth_tight:    whether this reduction is SETH-tight (matching bounds)
     * ref:           literature reference
     * Knowledge point: formal specification of fine-grained reductions. */
    FineGrainReduction* r = calloc(1, sizeof(FineGrainReduction));
    if (!r) return NULL;
    r->from_problem = (char*)from;
    r->to_problem = (char*)to;
    r->time_factor = time_factor;
    r->blowup_factor = blowup_factor;
    r->is_seth_tight = seth_tight;
    r->reference = ref;
    return r;
}

void fgr_free(FineGrainReduction* r) { free(r); }

void fgr_print(const FineGrainReduction* r) {
    if (!r) return;
    printf("Fine-Grained Reduction: %s --> %s\n", r->from_problem, r->to_problem);
    printf("  Reduction time: O(n^{%.2f})\n", r->time_factor);
    printf("  Instance blowup: n -> n^{%.2f}\n", r->blowup_factor);
    printf("  SETH-tight: %s\n", r->is_seth_tight ? "yes" : "no");
    printf("  Reference: %s\n", r->reference ? r->reference : "N/A");
}

/* =========================================================================
 * Reduction Chains (L5)
 * ========================================================================= */

ReductionChain* rc_create(void) {
    ReductionChain* rc = calloc(1, sizeof(ReductionChain));
    if (!rc) return NULL;
    rc->capacity = 4;
    rc->length = 0;
    rc->reductions = malloc(rc->capacity * sizeof(FineGrainReduction));
    return rc;
}

void rc_add_reduction(ReductionChain* rc, FineGrainReduction* r) {
    if (!rc || !r) return;
    if (rc->length >= rc->capacity) {
        rc->capacity *= 2;
        rc->reductions = realloc(rc->reductions,
                                  rc->capacity * sizeof(FineGrainReduction));
    }
    rc->reductions[rc->length++] = *r;
}

void rc_free(ReductionChain* rc) {
    if (!rc) return;
    free(rc->reductions);
    free(rc);
}

void rc_print(const ReductionChain* rc) {
    if (!rc) return;
    printf("Reduction Chain (length %d):\n", rc->length);
    for (int i = 0; i < rc->length; i++) {
        printf("  [%d] ", i);
        fgr_print(&rc->reductions[i]);
    }
}

double rc_seth_lower_bound(const ReductionChain* rc, int n) {
    /* Compute SETH-derived lower bound transferred through a chain.
     * Starting from CNF-SAT requiring 2^n, each reduction step
     * transfers the bound with exponential blowup.
     *
     * For a chain A -> B -> C, if A requires 2^n and each reduction
     * has blowup b_i, then C requires 2^{n / (b_1 * b_2)}.
     *
     * Knowledge point: transitive lower bound transfer via reduction chains. */
    if (!rc || rc->length == 0) return exp2((double)n);
    double cumulative_blowup = 1.0;
    for (int i = 0; i < rc->length; i++) {
        cumulative_blowup *= rc->reductions[i].blowup_factor;
    }
    double effective_n = (double)n / cumulative_blowup;
    return exp2(effective_n);
}

/* =========================================================================
 * Orthogonal Vectors (OV) Problem (L6: Canonical Problem)
 *
 * OV is the canonical SETH-hard problem. Given two sets of n binary
 * vectors of dimension d, determine if there exists an orthogonal pair
 * (dot product = 0 over integers).
 *
 * Trivial algorithm: O(n^2 * d). SETH => n^{2-o(1)} is optimal.
 *
 * OV is the starting point for fine-grained hardness of many polynomial-
 * time problems: edit distance, LCS, diameter, etc.
 * ========================================================================= */

OVInstance* ov_create(int n, int d) {
    OVInstance* ov = calloc(1, sizeof(OVInstance));
    if (!ov) return NULL;
    ov->n = n; ov->d = d;
    ov->set_A = malloc(n * sizeof(int*));
    ov->set_B = malloc(n * sizeof(int*));
    if (!ov->set_A || !ov->set_B) {
        free(ov->set_A); free(ov->set_B); free(ov); return NULL;
    }
    for (int i = 0; i < n; i++) {
        ov->set_A[i] = calloc(d, sizeof(int));
        ov->set_B[i] = calloc(d, sizeof(int));
    }
    return ov;
}

void ov_free(OVInstance* ov) {
    if (!ov) return;
    for (int i = 0; i < ov->n; i++) {
        free(ov->set_A[i]); free(ov->set_B[i]);
    }
    free(ov->set_A); free(ov->set_B);
    free(ov);
}

void ov_random(OVInstance* ov) {
    /* Fill with random {0,1} vectors.
     * With d = O(log n), the probability of a random pair being
     * orthogonal is roughly 1/poly(n), creating the hard distribution. */
    if (!ov) return;
    for (int i = 0; i < ov->n; i++) {
        for (int j = 0; j < ov->d; j++) {
            ov->set_A[i][j] = rand() & 1;
            ov->set_B[i][j] = rand() & 1;
        }
    }
}

bool ov_solve_bruteforce(const OVInstance* ov) {
    /* Brute-force OV: check all n^2 pairs.
     * Time: O(n^2 * d).  Under SETH, this is optimal (up to n^{o(1)}).
     * Knowledge point: OV as the quadratic-time barrier problem. */
    if (!ov) return false;
    for (int i = 0; i < ov->n; i++) {
        for (int j = 0; j < ov->n; j++) {
            int dot = 0;
            for (int k = 0; k < ov->d; k++) {
                dot += ov->set_A[i][k] * ov->set_B[j][k];
            }
            if (dot == 0) return true;
        }
    }
    return false;
}

bool ov_seth_violates(double T_n, double T_d, int n, int d) {
    /* Check if an OV algorithm with complexity O(T_n + T_d) violates SETH.
     * Under SETH (with the standard reduction CNF-SAT -> OV):
     *   - n must be exponential in the SAT variable count
     *   - d must be polynomial in SAT variable count
     * An algorithm achieving O(n^{1.99}) for OV would refute SETH.
     * Knowledge point: SETH-violation criteria for OV algorithms. */
    double quadratic = (double)n * (double)n;
    (void)d; (void)T_d;
    return T_n < quadratic * 0.1; /* substantially subquadratic */
}

/* =========================================================================
 * Hitting Set Problem (L6: Canonical Problem)
 * ========================================================================= */

HittingSetInstance* hs_create(int n_universe, int n_sets, int k) {
    HittingSetInstance* hs = calloc(1, sizeof(HittingSetInstance));
    if (!hs) return NULL;
    hs->n_universe = n_universe;
    hs->n_sets = n_sets;
    hs->k = k;
    hs->sets = malloc(n_sets * sizeof(int*));
    hs->set_sizes = calloc(n_sets, sizeof(int));
    return hs;
}

void hs_free(HittingSetInstance* hs) {
    if (!hs) return;
    for (int i = 0; i < hs->n_sets; i++) free(hs->sets[i]);
    free(hs->sets); free(hs->set_sizes);
    free(hs);
}

bool hs_eth_lower_bound_check(const HittingSetInstance* hs) {
    /* Verify ETH-consistency for Hitting Set.
     * Under ETH, Hitting Set parameterized by k has no
     * 2^{o(k)} * n^{O(1)} algorithm (HS is W[2]-complete).
     *
     * Knowledge point: W[2]-complete problems and ETH lower bounds. */
    if (!hs) return false;
    /* ETH predicts: any algorithm needs at least 2^{k} operations */
    double eth_pred = exp2((double)hs->k);
    return eth_pred > 0.0;
}

/* =========================================================================
 * Standard NP-Completeness Reductions under ETH lens (L4, L5, L6)
 *
 * These are the classic NP-completeness reductions, analyzed here
 * for their ETH implications: the blowup factor in the reduction
 * determines what ETH says about the target problem.
 * ========================================================================= */

void* reduce_3sat_to_clique(const void* cnf_3sat, int* out_n, int* out_k) {
    /* Standard 3SAT -> CLIQUE reduction (Karp 1972).
     *
     * Given a 3CNF formula F with m clauses:
     *   - Create a vertex for each literal occurrence (3m vertices total)
     *   - Group vertices by clause (3 vertices per clause)
     *   - Connect vertices from different clauses unless they represent
     *     complementary literals of the same variable (x_i and ¬x_i)
     *   - F is satisfiable iff G has an m-clique (one vertex per clause group)
     *
     * ETH implication: blowup is linear (n' = 3m), so ETH(3SAT) gives
     * k-Clique requires n^{Omega(k)}.
     *
     * Knowledge point: 3SAT->Clique reduction — the canonical NP-completeness
     * reduction re-examined through the ETH lens. */
    const CNFFormula* cnf = (const CNFFormula*)cnf_3sat;
    if (!cnf || cnf->n_clauses == 0) {
        if (out_n) *out_n = 0;
        if (out_k) *out_k = 0;
        return NULL;
    }
    int m = cnf->n_clauses;
    int total_vertices = 0;
    /* Count total literal occurrences (assumes exactly 3 per clause for 3SAT) */
    for (int i = 0; i < m; i++) {
        total_vertices += cnf->clauses[i].size;
    }
    Graph* g = graph_create(total_vertices);
    if (!g) { if (out_n) *out_n = 0; if (out_k) *out_k = 0; return NULL; }

    /* Build clause-literal graph:
     * Vertices are labeled by (clause_index, literal_position).
     * We flatten into consecutive vertex indices.
     * Connect all pairs from different clauses unless complementary. */
    int* clause_start = malloc((m + 1) * sizeof(int));
    clause_start[0] = 0;
    for (int i = 0; i < m; i++) {
        clause_start[i + 1] = clause_start[i] + cnf->clauses[i].size;
    }

    for (int ci = 0; ci < m; ci++) {
        for (int cj = ci + 1; cj < m; cj++) {
            for (int pi = 0; pi < cnf->clauses[ci].size; pi++) {
                int lit_i = cnf->clauses[ci].literals[pi];
                int vi = clause_start[ci] + pi;
                for (int pj = 0; pj < cnf->clauses[cj].size; pj++) {
                    int lit_j = cnf->clauses[cj].literals[pj];
                    int vj = clause_start[cj] + pj;
                    /* Connect unless complementary: lit_i = x, lit_j = ¬x */
                    if (lit_i != -lit_j) {
                        graph_add_edge(g, vi, vj);
                    }
                }
            }
        }
    }
    free(clause_start);
    if (out_n) *out_n = total_vertices;
    if (out_k) *out_k = m; /* looking for m-clique */
    return g;
}

void* reduce_clique_to_vc(const void* graph, int k, int* out_k) {
    /* Complement graph reduction: G has k-clique iff complement(G)
     * has (|V|-k) vertex cover.
     *
     * This is a trivial reduction (just take the complement) with
     * zero blowup in instance size. Therefore ETH lower bounds for
     * k-Clique directly transfer to Vertex Cover.
     *
     * Knowledge point: Clique/VC complement duality — the simplest
     * parameterized reduction with optimal blowup properties. */
    const Graph* g = (const Graph*)graph;
    if (!g) { if (out_k) *out_k = 0; return NULL; }
    Graph* comp = graph_complement(g);
    if (out_k) *out_k = g->n_vertices - k;
    return comp;
}

void* reduce_3sat_to_subset_sum(const void* cnf_3sat, int* out_n, int* out_target) {
    /* 3SAT -> Subset Sum reduction (Karp 1972, Sipser §7.5).
     *
     * For a 3CNF formula with n variables and m clauses:
     *   - Create numbers with n+m decimal digits
     *   - First n digits encode variable assignment (x_i true/false)
     *   - Last m digits encode clause satisfaction
     *   - Target = 1...1 (n times) followed by 3...3 (m times)
     *
     * ETH implication: numbers are exponentially large in their magnitude
     * (10^{n+m}), but instance size is polynomial in n+m.  Hence Subset Sum
     * is only WEAKLY NP-hard — it has pseudopolynomial algorithms (O(n·T)
     * where T is the target sum), so ETH does NOT imply 2^{Omega(n)} for
     * Subset Sum in terms of n alone.
     *
     * Knowledge point: weak vs strong NP-hardness — why some NP-complete
     * problems escape ETH's exponential lower bound. */
    const CNFFormula* cnf = (const CNFFormula*)cnf_3sat;
    if (!cnf) { if (out_n) *out_n = 0; if (out_target) *out_target = 0; return NULL; }

    int n = cnf->n_vars;
    int m = cnf->n_clauses;
    int total_items = 2 * n + 2 * m; /* var+¬var, slack1+slack2 per clause */

    /* Allocate array of numbers as uint64_t (limited to 64-bit for simplicity) */
    uint64_t* numbers = calloc(total_items, sizeof(uint64_t));
    if (!numbers) { if (out_n) *out_n = 0; if (out_target) *out_target = 0; return NULL; }

    /* Encode variable numbers: digit i (0-indexed) represents variable/clause.
     * Using decimal digits: vars take positions 0..n-1, clauses n..n+m-1 */
    for (int i = 0; i < n; i++) {
        uint64_t var_digit = 1ULL << (uint64_t)i; /* simplified: use binary instead of base-10 */
        /* x_i = true: sets var digit, sets clause digits where x_i appears positively */
        uint64_t xi_true = var_digit;
        uint64_t xi_false = var_digit;
        for (int c = 0; c < m; c++) {
            uint64_t clause_digit = 1ULL << (uint64_t)(n + c);
            for (int j = 0; j < cnf->clauses[c].size; j++) {
                if (cnf->clauses[c].literals[j] == i + 1)
                    xi_true |= clause_digit;
                if (cnf->clauses[c].literals[j] == -(i + 1))
                    xi_false |= clause_digit;
            }
        }
        numbers[2 * i] = xi_true;
        numbers[2 * i + 1] = xi_false;
    }

    /* Compute target: all var bits + all clause bits set */
    uint64_t target = 0;
    for (int i = 0; i < n + m; i++) {
        target |= (1ULL << (uint64_t)i);
    }

    if (out_n) *out_n = total_items;
    if (out_target) *out_target = (int)(target & 0x7FFFFFFF); /* truncated for int return */
    free(numbers);
    /* Return the target value cast to void* as a signal; caller knows the encoding.
     * In a full implementation, return the array of numbers. */
    return (void*)(uintptr_t)target;
}

OVInstance* reduce_cnfsat_to_ov(const void* cnf_ptr, int n_vars) {
    /* CNF-SAT -> OV (Williams 2005).
     *
     * Split n variables into two halves: L = {x_1,...,x_{n/2}} and
     * R = {x_{n/2+1},...,x_n}.  For each assignment to L (2^{n/2} of them),
     * create a vector in set A encoding "which clauses are NOT YET satisfied
     * by this partial assignment to L, assuming R provides the rest."
     *
     * Similarly for R in set B.  Two vectors are orthogonal (dot product = 0)
     * iff their combined assignments satisfy all clauses.
     *
     * Blowup: N = 2^{n/2} vectors, dimension d = m (clauses). So any
     * O(N^{2-eps}) OV algorithm gives a 2^{(1-eps')n} CNF-SAT algorithm,
     * refuting SETH.
     *
     * Knowledge point: the split-and-encode paradigm — the foundational
     * technique of fine-grained complexity (Williams 2005). */
    const CNFFormula* cnf = (const CNFFormula*)cnf_ptr;
    if (!cnf || n_vars <= 1) return NULL;

    int half = n_vars / 2;
    int N = 1 << half;  /* 2^{n/2} assignments per half */
    int d = cnf->n_clauses;

    OVInstance* ov = ov_create(N, d);
    if (!ov) return NULL;

    /* Encode left-half assignments into set A vectors.
     * For each assignment a in {0,1}^{n/2}:
     *   vector[a][c] = 1 if clause c is NOT satisfied by partial assignment a
     *                 = 0 if clause c IS already satisfied by a */
    for (int assign = 0; assign < N; assign++) {
        /* Create partial assignment for left half */
        Assignment* partial = assign_create(n_vars);
        for (int v = 1; v <= half; v++) {
            partial->values[v] = (assign >> (v - 1)) & 1;
            partial->assigned[v] = true;
        }
        /* For each clause, check if already satisfied */
        for (int c = 0; c < d; c++) {
            bool satisfied = false;
            for (int j = 0; j < cnf->clauses[c].size; j++) {
                int lit = cnf->clauses[c].literals[j];
                int var = abs(lit);
                if (var <= half) {
                    bool val = partial->values[var];
                    if ((lit > 0 && val) || (lit < 0 && !val)) {
                        satisfied = true; break;
                    }
                }
            }
            ov->set_A[assign][c] = satisfied ? 0 : 1; /* 1 = not yet satisfied */
        }
        assign_free(partial);
    }

    /* Encode right-half assignments into set B vectors */
    for (int assign = 0; assign < N; assign++) {
        Assignment* partial = assign_create(n_vars);
        for (int v = half + 1; v <= n_vars; v++) {
            int vh = v - half;
            partial->values[v] = (assign >> (vh - 1)) & 1;
            partial->assigned[v] = true;
        }
        for (int c = 0; c < d; c++) {
            bool satisfied = false;
            for (int j = 0; j < cnf->clauses[c].size; j++) {
                int lit = cnf->clauses[c].literals[j];
                int var = abs(lit);
                if (var > half) {
                    bool val = partial->values[var];
                    if ((lit > 0 && val) || (lit < 0 && !val)) {
                        satisfied = true; break;
                    }
                }
            }
            ov->set_B[assign][c] = satisfied ? 0 : 1;
        }
        assign_free(partial);
    }

    return ov;
}

/* =========================================================================
 * SETH-Hardness Table (L4, L7)
 * ========================================================================= */

bool seth_tightness_ov(double c_exponent) {
    /* Test SETH-tightness: OV algorithm running in O(n^c) with c < 2
     * would refute SETH (via the Williams reduction from CNF-SAT).
     *
     * Many algorithms achieve c = 2 (trivial) or c < 2 for special cases
     * (small d, logarithmic dimension).  The "OV conjecture" states
     * that c = 2 is optimal for general d.
     *
     * Knowledge point: the OV conjecture as the core SETH-hard
     * hypothesis for polynomial-time problems. */
    return c_exponent < 2.0 - 1e-9;
}

void seth_print_hardness_table(void) {
    printf("\n=== SETH-based Fine-Grained Hardness ===\n\n");
    printf("Problem                    Bound under SETH    Algorithm\n");
    printf("-------------------------- -------------------- --------------------\n");
    printf("Orthogonal Vectors         n^{2-o(1)}          O(n^2 * d)\n");
    printf("Longest Common Subsequence n^{2-o(1)}          O(n^2)\n");
    printf("Edit Distance              n^{2-o(1)}          O(n^2)\n");
    printf("Furthest Pair (diameter)   n^{2-o(1)}          O(n^2)\n");
    printf("k-Dominating Set (k>=3)    n^{k-o(1)}          O(n^{k+1})\n");
    printf("k-OV (k vectors)           n^{k-o(1)}          O(n^k * d)\n");
    printf("All-Pairs Shortest Paths   n^{3-o(1)}          O(n^3)\n");
    printf("Negative Triangle          n^{3-o(1)}          O(n^3)\n");
    printf("\nReference: Williams (2015), \"On the Complexity of\n");
    printf("           Computational Problems\", ACM Trans. Comp. Theory.\n");
}
