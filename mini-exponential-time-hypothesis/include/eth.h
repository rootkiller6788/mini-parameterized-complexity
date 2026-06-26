#ifndef ETH_H
#define ETH_H

/*
 * mini-exponential-time-hypothesis (mini-eth)
 *
 * Implements the Exponential Time Hypothesis (ETH) and Strong Exponential
 * Time Hypothesis (SETH) as formalized by Impagliazzo & Paturi (1999) and
 * Calabro, Impagliazzo & Paturi (2009).
 *
 * Reference: Impagliazzo & Paturi, "On the Complexity of k-SAT",
 *            Journal of Computer and System Sciences 62(2):367-375, 2001.
 *
 * Knowledge Coverage:
 *   L1 - Core definitions: SATInstance, CNFFormula, ETHVariant, SETHVariant
 *   L2 - Core concepts:   subexponential time, sparsification, fine-grained
 *   L3 - Math structures:  CNF, clause, literal representations
 *   L4 - Fundamental laws: ETH, SETH, sparsification lemma
 */

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

/* ---------------------------------------------------------------------------
 * L1 / L3: Mathematical structures for SAT and CNF
 * ------------------------------------------------------------------------- */

/** A signed integer literal: +v for variable v, -v for negated variable v.
 *  Variables are 1-indexed (1..n). */
typedef int Literal;

/** Single clause: array of literals. Empty clause (size=0) is false. */
typedef struct {
    Literal* literals;
    int      size;
    int      capacity;
} Clause;

/** CNF formula: conjunction of clauses over n boolean variables. */
typedef struct {
    int      n_vars;       /* number of boolean variables (1-indexed) */
    int      n_clauses;    /* number of clauses */
    Clause*  clauses;      /* array of clauses */
    int      clause_cap;   /* capacity of clauses array */
} CNFFormula;

/** A Boolean (partial) assignment: array of n+1 bools (index 0 unused).
 *  assigned[v] is true iff variable v has been given a value.
 *  values[v] is meaningful only when assigned[v] is true. */
typedef struct {
    bool*    values;       /* values[v] = truth value of variable v */
    bool*    assigned;     /* assigned[v] = true iff variable v is set */
    int      n_vars;
} Assignment;

/* ---------------------------------------------------------------------------
 * L1 / L4: ETH and SETH formal variants
 * ------------------------------------------------------------------------- */

/** Variants of ETH as studied in the literature.
 *
 *  ETH_STRONG:   3-SAT requires time 2^{alpha*n} for some alpha>0 (strongest)
 *  ETH_WEAK:     3-SAT is not in DTIME(2^{o(n)}) (original IP'99)
 *  ETH_CLIQUE:   k-CLIQUE cannot be solved in time n^{o(k)}
 *  ETH_FPT:      FPT != W[1] (parameterized consequence)
 *  ETH_EXACT:    No subexponential algorithm for any NP-complete problem
 *
 * Reference: Lokshtanov, Marx, Saurabh, "Lower bounds based on the
 *            Exponential Time Hypothesis", EATCS Bulletin 105, 2011.
 */
typedef enum {
    ETH_STRONG,     /* ∃ α>0: 3-SAT ∉ DTIME(2^{α·n})  */
    ETH_WEAK,       /* 3-SAT ∉ DTIME(2^{o(n)})        */
    ETH_CLIQUE,     /* k-CLIQUE ∉ DTIME(n^{o(k)})     */
    ETH_FPT,        /* FPT ≠ W[1]                      */
    ETH_EXACT       /* NP ⊄ SUBEXP                    */
} ETHVariant;

/** A formal ETH statement with parameters.
 *
 *  For ETH_STRONG: alpha = min constant such that 3-SAT ∈ DTIME(2^{α·n})
 *                   ETH asserts alpha > 0.
 *  For ETH_WEAK:   alpha = 0 (merely states 2^{o(n)} insufficient)
 */
typedef struct {
    ETHVariant   variant;
    double       alpha;         /* exponential constant */
    const char*  description;   /* textual description */
    bool         implied_by_seth;
} ETHStatement;

/** SETH variants.
 *
 *  SETH_STANDARD:  CNF-SAT requires 2^{(1-ε)n} time for all ε>0
 *  SETH_CNFSAT:    ∀ε>0, ∃k: k-SAT on n vars requires 2^{(1-ε)n}
 *  SETH_OV:        Orthogonal Vectors requires n^{2-o(1)} (SETH-hard)
 *  SETH_HITTING:   Hitting Set requires (2-ε)^n (SETH-hard)
 */
typedef enum {
    SETH_STANDARD,
    SETH_CNFSAT,
    SETH_OV,
    SETH_HITTING
} SETHVariant;

typedef struct {
    SETHVariant  variant;
    double       epsilon;       /* ε for (1-ε)n exponent */
    const char*  description;
    bool         refutes_eth_if_false;
} SETHStatement;

/* ---------------------------------------------------------------------------
 * L5: Sparse/dense SAT, sparsification parameters
 * ------------------------------------------------------------------------- */

/** Sparsification Lemma (Impagliazzo, Paturi, Zane 2001):
 *  For any ε>0, every k-CNF formula F with n variables can be expressed
 *  as the disjunction of 2^{ε·n} k-CNF formulas, each having at most
 *  c(k,ε)·n clauses.
 *
 *  This reduces dense k-SAT to sparse k-SAT with a subexponential
 *  branching factor.
 */
typedef struct {
    double epsilon;          /* branching factor ε */
    int    k;                /* clause width k */
    double c_ke;             /* constant c(k,ε) from sparsification lemma */
    int    max_clauses;      /* c(k,ε) * n_vars upper bound */
} SparsificationParams;

/* =========================================================================
 * Core API
 * ========================================================================= */

/* --- SAT / CNF Construction --- */

/** Create empty CNF formula with n variables and initial clause capacity. */
CNFFormula* cnf_create(int n_vars, int clause_capacity);

/** Free CNF formula and all internal allocations. */
void cnf_free(CNFFormula* cnf);

/** Add a clause to the CNF, expanding capacity if needed. Returns clause index. */
int cnf_add_clause(CNFFormula* cnf, const Literal* lits, int n_lits);

/** Print CNF formula in DIMACS-like format. */
void cnf_print(const CNFFormula* cnf, FILE* out);

/** Create a random k-CNF formula with m clauses. */
CNFFormula* cnf_random(int n_vars, int k, int m);

/** Create all-true assignment. */
Assignment* assign_create(int n_vars);

/** Release assignment. */
void assign_free(Assignment* a);

/** Evaluate a clause under a given assignment. Returns true if satisfied. */
bool clause_eval(const Clause* c, const Assignment* a);

/** Evaluate a CNF formula under a given assignment. */
bool cnf_eval(const CNFFormula* cnf, const Assignment* a);

/** Check if partial assignment satisfies a clause. Unset vars (values[v]==false
 *  with literal matching) are treated as potentially satisfying. */
bool clause_might_satisfy(const Clause* c, const Assignment* a);

/* --- Brute Force SAT --- */

/** Brute force SAT solver: enumerate all 2^n assignments.
 *  Time: O(2^n · |F|).  This is the naive benchmark that ETH claims is optimal. */
bool sat_brute_force(const CNFFormula* cnf);

/** Count the number of satisfying assignments via brute force.
 *  Time: O(2^n · |F|).  Returns count. */
uint64_t sat_count_brute_force(const CNFFormula* cnf);

/** Branch-and-bound SAT solver with unit propagation.
 *  Better than brute force but still exponential under ETH. */
bool sat_dpll(CNFFormula* cnf);

/* --- ETH Core Functions --- */

/** Create a formal ETH statement object. */
ETHStatement* eth_statement_create(ETHVariant variant, double alpha);

/** Release ETH statement. */
void eth_statement_free(ETHStatement* s);

/** Print an ETH statement. */
void eth_statement_print(const ETHStatement* s);

/** Compute the ETH-predicted lower bound for 3-SAT on n variables.
 *  Returns 2^{α·n} where α is the best-known constant.
 *  Under ETH: α ≥ δ > 0 for some fixed δ.
 *  Best known upper bound: α ≤ 0.386... (randomized, 2024).
 */
double eth_lower_bound_3sat(int n_vars);

/** Compute lower bound for general k-SAT.
 *  ETH: k-SAT requires 2^{α_k · n} with lim_{k→∞} α_k = 1.
 *  This is a key structural property of the k-SAT hierarchy.
 */
double eth_lower_bound_ksat(int n_vars, int k);

/** Compute the (hypothetical) number of operations needed under ETH.
 *  Returns ceil(s_k^n) where s_k = 2^{α_k} is the k-SAT constant.
 */
uint64_t eth_operations_ksat(int n_vars, int k);

/** Compute ETH-implied lower bound for k-Clique parameterized by k.
 *  ETH ⇒ k-CLIQUE ∉ DTIME(f(k) · n^{o(k)}) for any computable f.
 *  Returns n^{k/3} as the approximate lower bound bound.
 */
double eth_lower_bound_kclique(int n, int k);

/** Compute ETH-implied lower bound for Vertex Cover parameterized by k.
 *  ETH ⇒ no 2^{o(k)} · n^{O(1)} algorithm for VC.
 *  Returns 2^{k} · n as lower bound.
 */
double eth_lower_bound_vertex_cover(int n, int k);

/** Compute ETH lower bound for k-Dominating Set.
 *  ETH ⇒ k-DomSet ∉ DTIME(n^{o(k)}).
 */
double eth_lower_bound_kdomset(int n, int k);

/** Check whether a given claimed algorithm complexity violates ETH.
 *  Returns true if the claimed complexity (e.g., n^{o(k)}) contradicts ETH.
 */
bool eth_violates(double claimed_time, int n, int k);

/* --- SETH Core Functions --- */

/** Create a formal SETH statement. */
SETHStatement* seth_statement_create(SETHVariant variant, double epsilon);

/** Release SETH statement. */
void seth_statement_free(SETHStatement* s);

/** Print SETH statement. */
void seth_statement_print(const SETHStatement* s);

/** The SETH limit: for every ε>0, there exists k such that k-SAT
 *  cannot be solved in O(2^{(1-ε)n}).  This function computes the
 *  hypothetical SETH threshold for given n,k,ε.
 */
double seth_threshold(int n_vars, int k, double epsilon);

/** Check whether a claimed algorithm would refute SETH.
 *  An algorithm solving CNF-SAT in 2^{(1-δ)n} for some δ>0
 *  would refute SETH.
 */
bool seth_would_refute(double exponent_base, int n_vars);

/** Compute N^2 SETH-hardness: OV requires n^{2-o(1)} under SETH.
 *  Returns the quadratic threshold n^2 as the SETH lower bound.
 */
double seth_ov_lower_bound(int n);

/** Compute SETH lower bound for k-Dominating Set on n vertices.
 *  SETH ⇒ k-DomSet requires n^{k-o(1)} in general graphs.
 */
double seth_kdomset_lower_bound(int n, int k);

/* --- ETH and Subexponential Time --- */

/** Determine whether time complexity T(n) = 2^{c·n^δ} is subexponential.
 *  Subexponential: δ < 1.  Exponential: δ = 1 (under ETH).
 *  Useful for classifying algorithm running times relative to ETH.
 */
bool eth_is_subexponential(double c, double delta);

/** Compute the exponent crossover point: given an algorithm with
 *  running time 2^{f(k)}·n^{O(1)}, at what k does the exponential
 *  term dominate?  Under ETH, this crossover is unavoidable.
 */
int eth_crossover_point(int n, double fk);

/** Print a comprehensive ETH/SETH status report. */
void eth_print_status(void);

/** Print ETH implications for parameterized complexity. */
void eth_print_implications(void);

/* =========================================================================
 * L7 / L8: Advanced ETH tools
 * ========================================================================= */

/** Compute the subexponential complexity class SUBEXP.
 *  SUBEXP = ∩_{ε>0} DTIME(2^{n^ε}).
 *  ETH asserts NP ⊄ SUBEXP.
 */
bool eth_subexp_class(double time_bound, int n);

/** The Exponential Time Hypothesis as a complexity-theoretic dividing line.
 *  Classifies algorithmic worlds into:
 *    Algorithmica:  ETH false, 3SAT has subexponential algorithms
 *    ETH World:     ETH true, exponential time is optimal
 */
typedef enum {
    WORLD_ALGORITHMICA,  /* ETH false: FPT=W[1], 3SAT ⊆ SUBEXP */
    WORLD_ETH,           /* ETH true: 2^{Ω(n)} optimal for 3SAT */
    WORLD_SETH,          /* SETH true: (2-ε)^n not enough for CNF-SAT */
    WORLD_UNKNOWN        /* Insufficient evidence */
} ETHWorld;

/** Classify the conjectured current world based on state of knowledge. */
ETHWorld eth_classify_world(void);

/** The Sparsification Lemma in action: determine the branching factor
 *  2^{ε·n} and per-formula clause bound c(k,ε)·n.
 */
SparsificationParams sparsification_compute(int k, double epsilon, int n_vars);

/** Count sparsified subformulas: returns ceil(2^{ε·n}). */
uint64_t sparsification_count(int n_vars, double epsilon);

#endif /* ETH_H */