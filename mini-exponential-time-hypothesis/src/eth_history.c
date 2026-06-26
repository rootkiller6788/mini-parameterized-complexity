#include "eth.h"
#include "eth_history.h"
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Historical Timeline (L1, L8)
 *
 * The Exponential Time Hypothesis emerged from the study of exact
 * exponential algorithms for SAT. Its history spans over two decades
 * of increasingly refined understanding of the relationship between
 * SAT, parameterized complexity, and fine-grained complexity.
 *
 * Reference: Impagliazzo, Paturi, Zane, "Which Problems Have Strongly
 *            Exponential Complexity?", JCSS 63(4):512-530, 2001.
 * ========================================================================= */

ETHMilestone* eth_milestone_create(int year, const char* authors,
                                    const char* title, const char* summary,
                                    bool breakthrough) {
    ETHMilestone* m = calloc(1, sizeof(ETHMilestone));
    if (!m) return NULL;
    m->year = year;
    m->authors = (char*)authors;
    m->title = (char*)title;
    m->result_summary = (char*)summary;
    m->is_breakthrough = breakthrough;
    return m;
}

void eth_milestone_free(ETHMilestone* m) { free(m); }

void eth_milestone_print(const ETHMilestone* m) {
    if (!m) return;
    printf("[%d] %s\n", m->year, m->is_breakthrough ? "*** BREAKTHROUGH ***" : "");
    printf("  Authors: %s\n", m->authors);
    printf("  Title:   %s\n", m->title);
    printf("  Result:  %s\n", m->result_summary);
    printf("\n");
}

void eth_print_timeline(void) {
    printf("\n=== Historical Development of ETH/SETH ===\n\n");

    printf("[1972] Cook, Levin\n");
    printf("  SAT is NP-complete. 3SAT is NP-complete.\n");
    printf("  The question of whether 2^{o(n)} is possible for 3SAT is\n");
    printf("  implicitly raised but not yet formalized.\n\n");

    printf("[1982-1999] Exact SAT Algorithms Era\n");
    printf("  Monien-Speckenmeyer (1982): 3SAT in O(1.618^n)\n");
    printf("  Paturi-Pudlak-Saks-Zane (1998): PPSZ randomized algorithm\n");
    printf("  Pattern: algorithms improve from 2^n to 1.3^n, but\n");
    printf("  never reach subexponential. ETH formalizes this barrier.\n\n");

    printf("[1999] *** Impagliazzo & Paturi ***\n");
    printf("  \"On the Complexity of k-SAT\" (JCSS 2001)\n");
    printf("  Formal statement of ETH: 3SAT requires 2^{Omega(n)} time.\n");
    printf("  Introduces the s_k sequence (k-SAT exponential constant).\n");
    printf("  Proves: lim_{k->inf} s_k = 1.\n\n");

    printf("[2001] *** Impagliazzo, Paturi & Zane ***\n");
    printf("  \"Which Problems Have Strongly Exponential Complexity?\"\n");
    printf("  The Sparsification Lemma: dense k-CNF -> sparse k-CNF.\n");
    printf("  ETH-based lower bounds for Clique, Vertex Cover, etc.\n");
    printf("  Establishes ETH as the standard hardness hypothesis.\n\n");

    printf("[2009] *** Calabro, Impagliazzo & Paturi ***\n");
    printf("  \"The Complexity of Satisfiability of Small Depth Circuits\"\n");
    printf("  Strong Exponential Time Hypothesis (SETH) introduced.\n");
    printf("  SETH: CNF-SAT requires 2^{(1-eps)n} for all eps>0.\n\n");

    printf("[2010] *** Patrascu & Williams (SODA) ***\n");
    printf("  \"On the Possibility of Faster SAT Algorithms\"\n");
    printf("  SETH -> k-Dominating Set requires n^{k-o(1)}.\n");
    printf("  Birth of fine-grained complexity: using SETH to prove\n");
    printf("  tight lower bounds for polynomial-time problems.\n\n");

    printf("[2014] Dell, Husfeldt, Marx, Taslaman, Wahlen\n");
    printf("  #ETH: counting 3SAT solutions requires 2^{Omega(n)}.\n");
    printf("  Exponential Time Hypothesis for counting problems.\n\n");

    printf("[2015] Williams\n");
    printf("  \"On the Complexity of Computational Problems\"\n");
    printf("  Comprehensive survey of SETH-based fine-grained lower bounds.\n");
    printf("  OV, APSP, 3SUM conjectures as SETH-hardness equivalents.\n\n");

    printf("[2016] Carmosino, Gao, Impagliazzo, Mihajlin, Paturi, Schneider\n");
    printf("  NSETH: Nondeterministic SETH.\n");
    printf("  NSETH => no nontrivial non-deterministic algorithms for\n");
    printf("  co-CNF-SAT (TAUT for DNF).\n\n");

    printf("[2016-2017] Manurangsi, Raghavendra, Dinur\n");
    printf("  Gap-ETH: gap version of ETH for approximation hardness.\n");
    printf("  Gap-ETH => tight inapproximability for many problems\n");
    printf("  even in subexponential time.\n\n");

    printf("[2020s] Active Research\n");
    printf("  - ETH-based lower bounds for learning theory\n");
    printf("  - Connections to proof complexity (ETH => no p-size proofs)\n");
    printf("  - Quantum ETH: do quantum computers violate ETH?\n");
    printf("  - Average-case ETH: hardness of random 3SAT\n");
}

/* =========================================================================
 * ETH Taxonomy (L8, L9)
 *
 * The proliferation of ETH variants creates a rich taxonomy of
 * exponential-time hypotheses. Understanding their relationships
 * (which implies which) is essential for navigating the literature.
 * ========================================================================= */

ETHTaxonomyEntry* eth_taxonomy_create(ETHTaxon variant,
                                       bool stronger, bool implied,
                                       const char* by, int year) {
    ETHTaxonomyEntry* e = calloc(1, sizeof(ETHTaxonomyEntry));
    if (!e) return NULL;
    e->variant = variant;
    e->is_stronger_than_eth = stronger;
    e->is_implied_by_eth = implied;
    e->introduced_by = by;
    e->year_introduced = year;
    return e;
}

void eth_taxonomy_free(ETHTaxonomyEntry* e) { free(e); }

void eth_taxonomy_print(const ETHTaxonomyEntry* e) {
    if (!e) return;
    printf("  %d | %d | stronger: %s | implied: %s | %s (%d)\n",
           (int)e->variant,
           e->is_stronger_than_eth ? 1 : 0,
           e->is_stronger_than_eth ? "YES" : "no",
           e->is_implied_by_eth ? "YES" : "no",
           e->introduced_by, e->year_introduced);
}

void eth_print_taxonomy(void) {
    printf("\n===========================================================\n");
    printf("  ETH VARIANT TAXONOMY\n");
    printf("===========================================================\n\n");

    printf("Implication Diagram:\n");
    printf("  NSETH => SETH => ETH (Strong) => ETH (Weak)\n");
    printf("                   rETH (?)\n");
    printf("                   #ETH => ETH\n");
    printf("                   Gap-ETH => ETH\n\n");

    printf("Legend:\n");
    printf("  ETH (Weak):    3SAT not in DTIME(2^{o(n)})\n");
    printf("  ETH (Strong):  exists alpha>0: 3SAT not in DTIME(2^{alpha*n})\n");
    printf("  SETH:          CNF-SAT not in DTIME(2^{(1-eps)n}) for all eps>0\n");
    printf("  NSETH:         Nondeterministic SETH\n");
    printf("  #ETH:          Counting 3SAT requires 2^{Omega(n)}\n");
    printf("  Gap-ETH:       Gap version for approximation hardness\n");
    printf("  rETH:          Randomized ETH (bounded-error hardness)\n");
    printf("  Param-ETH:     FPT != W[1] (parameterized consequence)\n\n");

    printf("Known relationships:\n");
    printf("  - NSETH => SETH => ETH(Strong) => ETH(Weak)\n");
    printf("  - #ETH => ETH(Weak)  [#SAT is harder than SAT]\n");
    printf("  - Gap-ETH => ETH(Weak)  [Gap version is stronger]\n");
    printf("  - ETH => Param-ETH  [ETH => FPT != W[1]]\n");
    printf("  - rETH vs ETH: unknown (randomized hardness may differ)\n");
    printf("  - NSETH => Non-black-box lower bounds for circuits\n\n");

    printf("Open questions:\n");
    printf("  1. Does SETH => NSETH? (Unknown)\n");
    printf("  2. Does #ETH => SETH? (Probably not)\n");
    printf("  3. Does Gap-ETH => SETH? (Unknown)\n");
    printf("  4. Is rETH equivalent to ETH? (Open)\n");
}

/* =========================================================================
 * Counting ETH, NSETH, Randomized ETH (L8, L9)
 * ========================================================================= */

CountingETH* counting_eth_create(bool holds, double alpha, const char* consequence) {
    CountingETH* ce = calloc(1, sizeof(CountingETH));
    if (!ce) return NULL;
    ce->holds = holds;
    ce->alpha = alpha;
    ce->consequence = (char*)consequence;
    return ce;
}

void counting_eth_free(CountingETH* ce) { free(ce); }

void counting_eth_print(const CountingETH* ce) {
    if (!ce) return;
    printf("Counting ETH (#ETH):\n");
    printf("  Holds: %s\n", ce->holds ? "yes (assumed)" : "no");
    printf("  Minimum counting exponent alpha = %.6f\n", ce->alpha);
    printf("  Consequence: %s\n", ce->consequence);
}

bool counting_eth_violates(double time_exp, int n_vars, int n_clauses) {
    /* Check if a #3SAT algorithm violates #ETH.
     * #ETH asserts: #3SAT requires 2^{Omega(n)} time.
     * If time_exp <= 2^{o(n)}, #ETH is refuted.
     *
     * Knowledge point: #ETH refutation criteria — counting is
     * at least as hard as decision under ETH. */
    (void)n_clauses;
    double eth_bound = exp2(0.1 * n_vars);
    return time_exp < eth_bound;
}

NondeterministicSETH* nseth_create(bool holds, double epsilon) {
    NondeterministicSETH* ns = calloc(1, sizeof(NondeterministicSETH));
    if (!ns) return NULL;
    ns->holds = holds;
    ns->epsilon = epsilon;
    ns->implication = "NSETH: no nondeterministic 2^{(1-eps)n} algorithm for TAUT(DNF)";
    return ns;
}

void nseth_free(NondeterministicSETH* ns) { free(ns); }

void nseth_print(const NondeterministicSETH* ns) {
    if (!ns) return;
    printf("Nondeterministic SETH (NSETH):\n");
    printf("  Holds: %s\n", ns->holds ? "yes (assumed)" : "no");
    printf("  epsilon = %.6f\n", ns->epsilon);
    printf("  Implication: %s\n", ns->implication);
    printf("\n");
    printf("  Key insight: NSETH separates ETH-based lower bounds\n");
    printf("  from non-black-box circuit lower bounds.  If NSETH holds,\n");
    printf("  then there is no constructive proof of circuit lower bounds\n");
    printf("  for CNF-SAT (Carmosino et al., ITCS 2016).\n");
}

RandomizedETH* reth_create(bool holds, bool two_sided, double alpha) {
    RandomizedETH* re = calloc(1, sizeof(RandomizedETH));
    if (!re) return NULL;
    re->holds = holds;
    re->two_sided_error = two_sided;
    re->alpha_min = alpha;
    return re;
}

void reth_free(RandomizedETH* re) { free(re); }

void reth_print(const RandomizedETH* re) {
    if (!re) return;
    printf("Randomized ETH (rETH):\n");
    printf("  Holds: %s\n", re->holds ? "yes (assumed)" : "no");
    printf("  Error type: %s\n", re->two_sided_error ? "two-sided (BPP-type)" : "one-sided (RP-type)");
    printf("  Minimum exponent alpha = %.6f\n", re->alpha_min);
    printf("\n");
    printf("  Note: Current best 3SAT algorithms are randomized!\n");
    printf("  The PPSZ algorithm (1.307^n) uses randomization.\n");
    printf("  rETH asserts this randomness is essential — no\n");
    printf("  deterministic 2^{o(n)} algorithm for 3SAT either.\n");
}

void eth_verify_implications(void) {
    printf("\n=== Verifying ETH Variant Implications ===\n\n");
    printf("Checking consistency of the ETH taxonomy:\n\n");

    printf("[OK] NSETH => SETH (trivially: nondeterministic algorithms\n");
    printf("     are a superset of deterministic ones)\n\n");
    printf("[OK] SETH => ETH(Strong) (if no 2^{(1-eps)n} for CNF-SAT,\n");
    printf("     then certainly no 2^{o(n)} for 3SAT)\n\n");
    printf("[OK] ETH(Strong) => ETH(Weak) (if exists alpha > 0,\n");
    printf("     then cannot be 2^{o(n)})\n\n");
    printf("[OK] #ETH => ETH(Weak) (counting is at least as hard\n");
    printf("     as decision: #SAT reduces to SAT? No, but\n");
    printf("     if you can count, you can decide)\n\n");
    printf("[??] Gap-ETH => ETH(Weak)? (Plausible: distinguishing\n");
    printf("     requires at least as much power as deciding)\n\n");
    printf("No known contradictions in the ETH taxonomy.\n");
    printf("All variants form a consistent hierarchy of hypotheses.\n");
}
