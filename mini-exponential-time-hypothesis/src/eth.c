#include "eth.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>

/* =========================================================================
 * CNF Formula Construction (L1: Definitions, L3: Mathematical Structures)
 *
 * Implements the canonical representation of Boolean formulas in
 * Conjunctive Normal Form (CNF) as used in SAT solving and complexity theory.
 * A CNF formula is a conjunction of clauses, each clause a disjunction of
 * literals (variables or their negations).
 *
 * Reference: Arora & Barak, "Computational Complexity: A Modern Approach"
 *            (2009), Chapter 2.
 * ========================================================================= */

CNFFormula* cnf_create(int n_vars, int clause_capacity) {
    /* Allocate and initialize an empty CNF formula.
     * n_vars: number of Boolean variables (1-indexed, 1..n_vars)
     * clause_capacity: initial capacity for the clauses array (auto-grows)
     * Returns: heap-allocated CNFFormula, caller must cnf_free().
     * Knowledge point: CNF data structure design for SAT solvers. */
    CNFFormula* cnf = calloc(1, sizeof(CNFFormula));
    if (!cnf) return NULL;
    cnf->n_vars = n_vars;
    cnf->n_clauses = 0;
    cnf->clause_cap = (clause_capacity > 0) ? clause_capacity : 8;
    cnf->clauses = calloc(cnf->clause_cap, sizeof(Clause));
    if (!cnf->clauses) { free(cnf); return NULL; }
    return cnf;
}

void cnf_free(CNFFormula* cnf) {
    /* Release all memory associated with a CNF formula.
     * Walks the clauses array freeing each clause's literal array,
     * then the clauses array itself, then the CNF struct.
     * Knowledge point: memory management patterns for graph-like structures. */
    if (!cnf) return;
    for (int i = 0; i < cnf->n_clauses; i++) {
        free(cnf->clauses[i].literals);
    }
    free(cnf->clauses);
    free(cnf);
}

int cnf_add_clause(CNFFormula* cnf, const Literal* lits, int n_lits) {
    /* Append a clause to the CNF formula. Auto-expands the clauses array
     * when capacity is reached (geometric growth, factor 2).
     * Each literal is a signed integer: positive = variable, negative = negated.
     * Returns: index of the new clause, or -1 on allocation failure.
     * Knowledge point: dynamic array growth strategy (amortized O(1)). */
    if (!cnf || !lits || n_lits <= 0) return -1;
    if (cnf->n_clauses >= cnf->clause_cap) {
        int new_cap = cnf->clause_cap * 2;
        Clause* tmp = realloc(cnf->clauses, new_cap * sizeof(Clause));
        if (!tmp) return -1;
        cnf->clauses = tmp;
        memset(&cnf->clauses[cnf->clause_cap], 0,
               (new_cap - cnf->clause_cap) * sizeof(Clause));
        cnf->clause_cap = new_cap;
    }
    Clause* c = &cnf->clauses[cnf->n_clauses];
    c->size = n_lits;
    c->capacity = n_lits;
    c->literals = malloc(n_lits * sizeof(Literal));
    if (!c->literals) return -1;
    memcpy(c->literals, lits, n_lits * sizeof(Literal));
    return cnf->n_clauses++;
}

void cnf_print(const CNFFormula* cnf, FILE* out) {
    /* Print CNF formula in DIMACS format: first line "p cnf V C",
     * then each clause as space-separated literals terminated by 0.
     * This is the standard format used by SAT competitions and solvers.
     * Knowledge point: DIMACS CNF interchange format (standard since 1993). */
    if (!cnf || !out) return;
    fprintf(out, "p cnf %d %d\n", cnf->n_vars, cnf->n_clauses);
    for (int i = 0; i < cnf->n_clauses; i++) {
        for (int j = 0; j < cnf->clauses[i].size; j++) {
            fprintf(out, "%d ", cnf->clauses[i].literals[j]);
        }
        fprintf(out, "0\n");
    }
}

CNFFormula* cnf_random(int n_vars, int k, int m) {
    /* Generate a random k-CNF formula with m clauses.
     * Each clause: k variables chosen uniformly at random from [1..n_vars],
     * each independently negated with probability 1/2.
     * This generates instances from the random k-SAT distribution,
     * which exhibits a sharp phase transition in satisfiability at
     * clause-to-variable ratio alpha = m/n (critical alpha_k).
     * Knowledge point: random k-SAT distribution and phase transitions
     * (Mitchell, Selman, Levesque 1992; Friedgut 1999). */
    CNFFormula* cnf = cnf_create(n_vars, m);
    if (!cnf) return NULL;
    Literal* lits = malloc(k * sizeof(Literal));
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < k; j++) {
            int v = (rand() % n_vars) + 1;
            lits[j] = (rand() & 1) ? v : -v;
        }
        cnf_add_clause(cnf, lits, k);
    }
    free(lits);
    return cnf;
}

/* =========================================================================
 * Assignment Operations (L3: Mathematical Structures)
 *
 * Boolean assignments are the semantic foundation of propositional logic.
 * An assignment maps each variable to {true, false}.
 * These functions implement the standard evaluation semantics.
 * ========================================================================= */

Assignment* assign_create(int n_vars) {
    /* Create a Boolean assignment for n_vars variables.
     * All variables are initially unset (assigned[v] = false).
     * values[v] is only meaningful when assigned[v] is true.
     * Knowledge point: Boolean assignment as partial function representation. */
    Assignment* a = calloc(1, sizeof(Assignment));
    if (!a) return NULL;
    a->n_vars = n_vars;
    a->values = calloc(n_vars + 1, sizeof(bool));
    a->assigned = calloc(n_vars + 1, sizeof(bool));
    if (!a->values || !a->assigned) {
        free(a->values); free(a->assigned); free(a); return NULL;
    }
    return a;
}

void assign_free(Assignment* a) {
    if (!a) return;
    free(a->values);
    free(a->assigned);
    free(a);
}

bool clause_eval(const Clause* c, const Assignment* a) {
    /* Evaluate a single clause under a complete assignment.
     * For unassigned variables, behavior is: treat the literal as
     * potentially satisfying (conservative for partial assignments).
     * For complete assignments, all variables should be assigned.
     * Knowledge point: Tarskian satisfaction semantics for propositional logic. */
    if (!c || !a) return false;
    if (c->size == 0) return false;
    for (int i = 0; i < c->size; i++) {
        int lit = c->literals[i];
        int var = abs(lit);
        if (var > a->n_vars) return false;
        if (!a->assigned[var]) continue; /* unset: might satisfy */
        bool val = a->values[var];
        if ((lit > 0 && val) || (lit < 0 && !val)) return true;
    }
    return false;
}

bool cnf_eval(const CNFFormula* cnf, const Assignment* a) {
    /* Evaluate an entire CNF formula under a complete assignment.
     * A CNF is satisfied iff ALL clauses are satisfied.
     * Returns false immediately on first unsatisfied clause (short-circuit).
     * Knowledge point: CNF semantics - conjunction of clause disjunctions. */
    if (!cnf || !a) return false;
    for (int i = 0; i < cnf->n_clauses; i++) {
        if (!clause_eval(&cnf->clauses[i], a)) return false;
    }
    return true;
}

bool clause_might_satisfy(const Clause* c, const Assignment* a) {
    /* Under a partial assignment, check if the clause could still be
     * satisfied (i.e., not all literals are falsified yet).
     * Returns false only when the clause is definitely falsified
     * (all literals are assigned and evaluate to false).
     * This is the key subroutine for unit propagation in DPLL.
     * Knowledge point: partial assignment evaluation and unit clause detection. */
    if (!c || !a) return false;
    if (c->size == 0) return false;
    bool has_unset = false;
    for (int i = 0; i < c->size; i++) {
        int lit = c->literals[i];
        int var = abs(lit);
        if (var > a->n_vars) return false;
        if (!a->assigned[var]) {
            has_unset = true;
            continue;
        }
        bool val = a->values[var];
        if ((lit > 0 && val) || (lit < 0 && !val)) {
            return true; /* clause satisfied */
        }
    }
    return has_unset;
}

/* =========================================================================
 * Brute Force SAT Solvers (L5: Algorithms, L6: Canonical Problems)
 *
 * The naive SAT algorithm enumerates all 2^n assignments. This is the
 * baseline against which ETH asserts optimality. Modern SAT solvers
 * dramatically outperform brute force in practice, but ETH claims this
 * is impossible in the worst case (for 3SAT).
 * ========================================================================= */

bool sat_brute_force(const CNFFormula* cnf) {
    /* Enumerate all 2^n assignments. Time: O(2^n * |F|).
     * This is the canonical exponential-time algorithm for SAT.
     * Under ETH, no algorithm can achieve 2^{o(n)} for 3SAT.
     * Bounded to n <= 30 for practical execution time.
     * Knowledge point: naive complete SAT enumeration as ETH baseline. */
    if (!cnf) return false;
    if (cnf->n_clauses == 0) return true;
    if (cnf->n_vars > 30) return false;
    Assignment* a = assign_create(cnf->n_vars);
    /* Mark all variables as assigned */
    for (int v = 1; v <= cnf->n_vars; v++) a->assigned[v] = true;
    uint64_t total = 1ULL << cnf->n_vars;
    for (uint64_t assign = 0; assign < total; assign++) {
        for (int v = 1; v <= cnf->n_vars; v++) {
            a->values[v] = (assign >> (v - 1)) & 1ULL;
        }
        if (cnf_eval(cnf, a)) {
            assign_free(a);
            return true;
        }
    }
    assign_free(a);
    return false;
}

uint64_t sat_count_brute_force(const CNFFormula* cnf) {
    /* Count all satisfying assignments via brute force enumeration.
     * This solves the canonical #SAT problem (counting SAT).
     * #ETH (Dell et al. 2014): #3SAT requires 2^{Omega(n)} time.
     * Knowledge point: #SAT counting complexity and #ETH connection. */
    if (!cnf) return 0;
    if (cnf->n_vars > 28) return 0;
    uint64_t count = 0;
    Assignment* a = assign_create(cnf->n_vars);
    for (int v = 1; v <= cnf->n_vars; v++) a->assigned[v] = true;
    uint64_t total = 1ULL << cnf->n_vars;
    for (uint64_t assign = 0; assign < total; assign++) {
        for (int v = 1; v <= cnf->n_vars; v++) {
            a->values[v] = (assign >> (v - 1)) & 1ULL;
        }
        if (cnf_eval(cnf, a)) count++;
    }
    assign_free(a);
    return count;
}

/* =========================================================================
 * DPLL Algorithm (L5: Algorithms/Methods)
 *
 * Davis-Putnam-Logemann-Loveland (DPLL) - the foundational complete SAT
 * algorithm (Davis, Logemann, Loveland 1962). Combines:
 *   1. Unit propagation: forced assignments from unit clauses
 *   2. Pure literal elimination: variables appearing in only one polarity
 *   3. Recursive branching: pick unassigned variable, try both values
 *
 * Time: O(2^n) worst-case, but much faster on structured instances.
 * DPLL is the ancestor of all modern CDCL (Conflict-Driven Clause Learning)
 * SAT solvers. Under ETH, worst-case exponential time is unavoidable.
 * ========================================================================= */

static int dpll_find_unit(const CNFFormula* cnf, const Assignment* a) {
    /* Find a unit clause: exactly one unassigned literal, all others false.
     * Returns:
     *   >0 / <0 : forced literal (positive = set true, negative = set false)
     *   0        : no unit clause found (but no conflict either)
     *   INT_MIN  : conflict detected (clause with all literals false)
     * Knowledge point: unit propagation - the core deduction rule in SAT solving. */
    for (int i = 0; i < cnf->n_clauses; i++) {
        const Clause* c = &cnf->clauses[i];
        int unset_count = 0, unset_lit = 0;
        bool satisfied = false;
        for (int j = 0; j < c->size; j++) {
            int lit = c->literals[j];
            int var = abs(lit);
            if (!a->assigned[var]) {
                unset_count++; unset_lit = lit;
                continue;
            }
            bool val = a->values[var];
            if ((lit > 0 && val) || (lit < 0 && !val)) {
                satisfied = true; break;
            }
        }
        if (!satisfied && unset_count == 1) return unset_lit;
        if (!satisfied && unset_count == 0) return INT_MIN; /* CONFLICT */
    }
    return 0; /* no unit clause, no conflict */
}

static bool dpll_pure_literal_assign(const CNFFormula* cnf, Assignment* a) {
    /* Pure literal elimination: if a variable appears only positively
     * (or only negatively) in all unresolved clauses, assign it to
     * satisfy all those clauses simultaneously.
     * This never hurts satisfiability: if the formula is SAT, it has a
     * satisfying assignment with pure literals set accordingly.
     * Knowledge point: pure literal rule - sound simplification for SAT. */
    int* pos_count = calloc(cnf->n_vars + 1, sizeof(int));
    int* neg_count = calloc(cnf->n_vars + 1, sizeof(int));
    bool changed = false;

    for (int i = 0; i < cnf->n_clauses; i++) {
        for (int j = 0; j < cnf->clauses[i].size; j++) {
            int lit = cnf->clauses[i].literals[j];
            int var = abs(lit);
            if (!a->assigned[var]) {
                if (lit > 0) pos_count[var]++; else neg_count[var]++;
            }
        }
    }

    for (int v = 1; v <= cnf->n_vars; v++) {
        if (!a->assigned[v]) {
            if (pos_count[v] > 0 && neg_count[v] == 0) {
                a->values[v] = true; a->assigned[v] = true; changed = true;
            } else if (neg_count[v] > 0 && pos_count[v] == 0) {
                a->values[v] = false; a->assigned[v] = true; changed = true;
            }
        }
    }
    free(pos_count); free(neg_count);
    return changed;
}

static bool dpll_recursive(CNFFormula* cnf, Assignment* a) {
    /* Recursive DPLL: check satisfaction, unit propagate, pure literal
     * elimination, then branch on the first unassigned variable.
     * Returns true if a satisfying assignment is found (stored in a).
     * Knowledge point: backtracking search with inference - the DPLL paradigm. */
    /* Check if all clauses are satisfied */
    bool all_sat = true;
    for (int i = 0; i < cnf->n_clauses; i++) {
        if (!clause_might_satisfy(&cnf->clauses[i], a)) return false;
        bool clause_def_sat = false;
        for (int j = 0; j < cnf->clauses[i].size; j++) {
            int lit = cnf->clauses[i].literals[j];
            int var = abs(lit);
            if (!a->assigned[var]) continue;
            bool val = a->values[var];
            if ((lit > 0 && val) || (lit < 0 && !val)) {
                clause_def_sat = true; break;
            }
        }
        if (!clause_def_sat) all_sat = false;
    }
    if (all_sat) return true;

    /* Unit propagation loop */
    int unit_lit;
    while ((unit_lit = dpll_find_unit(cnf, a)) != 0) {
        if (unit_lit == INT_MIN) return false; /* conflict detected */
        int var = abs(unit_lit);
        a->values[var] = (unit_lit > 0);
        a->assigned[var] = true;
    }

    /* Pure literal elimination */
    dpll_pure_literal_assign(cnf, a);

    /* Branch: pick first unassigned variable */
    int pick = 0;
    for (int v = 1; v <= cnf->n_vars; v++) {
        if (!a->assigned[v]) { pick = v; break; }
    }
    if (pick == 0) return true;

    /* Try false, then true */
    a->values[pick] = false; a->assigned[pick] = true;
    if (dpll_recursive(cnf, a)) return true;
    a->values[pick] = true;  a->assigned[pick] = true;
    if (dpll_recursive(cnf, a)) return true;

    /* Backtrack: unassign */
    a->assigned[pick] = false;
    return false;
}

bool sat_dpll(CNFFormula* cnf) {
    /* Public DPLL SAT solver entry point.
     * Returns true if the CNF formula is satisfiable.
     * This is the complete decision procedure for propositional logic.
     * Knowledge point: complete SAT decision via DPLL search. */
    if (!cnf) return false;
    if (cnf->n_clauses == 0) return true;
    Assignment* a = assign_create(cnf->n_vars);
    bool result = dpll_recursive(cnf, a);
    assign_free(a);
    return result;
}

/* =========================================================================
 * ETH Core Functions (L4: Fundamental Laws)
 *
 * The Exponential Time Hypothesis (Impagliazzo & Paturi 1999) asserts
 * that 3-SAT cannot be solved in subexponential time. This section
 * provides the formal framework for stating, parameterizing, and
 * computing lower bounds implied by ETH.
 *
 * Reference: Impagliazzo & Paturi, "On the Complexity of k-SAT",
 *            JCSS 62(2):367-375, 2001.
 * ========================================================================= */

ETHStatement* eth_statement_create(ETHVariant variant, double alpha) {
    /* Create a formal ETH statement descriptor.
     * ETH_STRONG: exists alpha>0: 3-SAT not in DTIME(2^{alpha*n})
     * ETH_WEAK:   3-SAT not in DTIME(2^{o(n)})
     * ETH_CLIQUE: k-CLIQUE not in DTIME(n^{o(k)})
     * ETH_FPT:    FPT != W[1]
     * ETH_EXACT:  NP not subset of SUBEXP
     * Knowledge point: taxonomy of ETH variants and their relative strengths. */
    ETHStatement* s = calloc(1, sizeof(ETHStatement));
    if (!s) return NULL;
    s->variant = variant;
    s->alpha = alpha;
    s->implied_by_seth = (variant == ETH_STRONG || variant == ETH_WEAK
                         || variant == ETH_CLIQUE);
    switch (variant) {
    case ETH_STRONG:
        s->description = "ETH (Strong): exists alpha>0 s.t. 3-SAT not in DTIME(2^{alpha*n})";
        break;
    case ETH_WEAK:
        s->description = "ETH (Weak/Original): 3-SAT not in DTIME(2^{o(n)})";
        break;
    case ETH_CLIQUE:
        s->description = "ETH (Clique): k-CLIQUE not in DTIME(n^{o(k)})";
        break;
    case ETH_FPT:
        s->description = "ETH (Parameterized): FPT != W[1]";
        break;
    case ETH_EXACT:
        s->description = "ETH (Exact): NP not subset of SUBEXP";
        break;
    default:
        s->description = "Unknown ETH variant";
    }
    return s;
}

void eth_statement_free(ETHStatement* s) { free(s); }

void eth_statement_print(const ETHStatement* s) {
    if (!s) return;
    printf("ETH Statement (%s):\n", s->description);
    printf("  Variant: ");
    switch (s->variant) {
    case ETH_STRONG:  printf("ETH_STRONG");  break;
    case ETH_WEAK:    printf("ETH_WEAK");    break;
    case ETH_CLIQUE:  printf("ETH_CLIQUE");  break;
    case ETH_FPT:     printf("ETH_FPT");     break;
    case ETH_EXACT:   printf("ETH_EXACT");   break;
    }
    printf("\n  alpha = %.6f\n", s->alpha);
    printf("  Implied by SETH: %s\n", s->implied_by_seth ? "yes" : "no");
}

double eth_lower_bound_3sat(int n_vars) {
    /* Compute ETH-predicted lower bound for 3-SAT: 2^{alpha_3 * n}.
     * Let s_3 = inf{c : 3SAT can be solved in O(2^{c*n})}.
     * ETH asserts s_3 > 0. Known bounds: 0 < s_3 <= 0.386 (Hertli 2014).
     * We use alpha_3 = 1/3 as a canonical conservative estimate.
     * Knowledge point: the s_k sequence and its limiting behavior (s_k -> 1). */
    double alpha_3 = 1.0 / 3.0;
    return exp2(alpha_3 * n_vars);
}

double eth_lower_bound_ksat(int n_vars, int k) {
    /* Lower bound for k-SAT: 2^{s_k * n} where s_k = 1 - 1/k.
     * Theorem (Impagliazzo, Paturi, Zane 2001): lim_{k->inf} s_k = 1.
     * The s_k sequence is monotonically increasing and s_k >= 1 - 1/k.
     * Knowledge point: k-SAT complexity scaling and the IPZ sparsification. */
    double s_k = 1.0 - 1.0 / (double)k;
    if (s_k < 0.0) s_k = 0.0;
    return exp2(s_k * n_vars);
}

uint64_t eth_operations_ksat(int n_vars, int k) {
    /* Return the minimum number of operations ETH predicts for k-SAT.
     * Useful for calibrating algorithm performance against ETH.
     * Knowledge point: ETH as a predictive tool for algorithm lower bounds. */
    double lower = eth_lower_bound_ksat(n_vars, k);
    if (lower >= (double)UINT64_MAX) return UINT64_MAX;
    return (uint64_t)ceil(lower);
}

double eth_lower_bound_kclique(int n, int k) {
    /* ETH-predicted lower bound for k-Clique: n^{Omega(k)}.
     * The naive enumerate-all-k-subsets algorithm takes O(n^k).
     * ETH asserts this cannot be improved to n^{o(k)} (under FPT reductions).
     * Reduction from 3SAT: m clauses -> graph with 3m vertices, k=m clique.
     * Knowledge point: ETH-based lower bound for the canonical W[1]-complete problem. */
    if (k <= 0) return 1.0;
    return pow((double)n, k / 3.0);
}

double eth_lower_bound_vertex_cover(int n, int k) {
    /* ETH-lower bound for Vertex Cover: 2^{Omega(k)} * n^{O(1)}.
     * VC is in FPT (bounded search tree, O(2^k * n)), but ETH asserts
     * the base cannot be 2^{o(k)}. Best current: O(1.2738^k) (CKX 2010).
     * Knowledge point: fine-grained optimality of FPT branching algorithms. */
    if (k <= 0) return (double)n;
    return exp2((double)k) * (double)n;
}

double eth_lower_bound_kdomset(int n, int k) {
    /* ETH lower bound for k-Dominating Set: n^{Omega(k)}.
     * k-DomSet is W[2]-complete. ETH => no f(k)*n^{o(k)} algorithm.
     * SETH further tightens this to n^{k-o(1)} (Patrascu & Williams 2010).
     * Knowledge point: W[2]-hardness and its ETH consequences. */
    if (k <= 0) return 1.0;
    return pow((double)n, k / 2.0);
}

bool eth_violates(double claimed_time, int n, int k) {
    /* Check whether a claimed algorithm complexity contradicts ETH.
     * Compares claimed_time against the ETH-implied lower bound for k-Clique.
     * Returns true if claimed_time is "too small" under ETH.
     * Knowledge point: algorithmic refutation of ETH - what would it take? */
    double eth_bound = eth_lower_bound_kclique(n, k);
    return claimed_time < eth_bound;
}

/* =========================================================================
 * SETH Core Functions (L4: Strong Exponential Time Hypothesis)
 *
 * SETH (Calabro, Impagliazzo, Paturi 2009) strengthens ETH by asserting
 * that CNF-SAT requires time 2^{(1-epsilon)n} for all epsilon > 0.
 * SETH is the foundation of fine-grained complexity theory.
 *
 * Reference: Calabro, Impagliazzo, Paturi, "The Complexity of Satisfiability
 *            of Small Depth Circuits", IWPEC 2009.
 * ========================================================================= */

SETHStatement* seth_statement_create(SETHVariant variant, double epsilon) {
    /* Create a formal SETH statement.
     * SETH_STANDARD: CNF-SAT requires (2-epsilon)^n for all epsilon>0
     * SETH_CNFSAT:   k-SAT analogue (there exists k for each epsilon)
     * SETH_OV:       Orthogonal Vectors requires n^{2-o(1)} (SETH-hard)
     * SETH_HITTING:  Hitting Set requires (2-epsilon)^n
     * Knowledge point: SETH variants and their fine-grained implications. */
    SETHStatement* s = calloc(1, sizeof(SETHStatement));
    if (!s) return NULL;
    s->variant = variant;
    s->epsilon = epsilon;
    s->refutes_eth_if_false = true;
    switch (variant) {
    case SETH_STANDARD:
        s->description = "SETH: For all eps>0, CNF-SAT requires 2^{(1-eps)n} time";
        break;
    case SETH_CNFSAT:
        s->description = "SETH (k-SAT form): For all eps>0, exists k: k-SAT requires 2^{(1-eps)n}";
        break;
    case SETH_OV:
        s->description = "SETH (OV): Orthogonal Vectors requires n^{2-o(1)} time";
        break;
    case SETH_HITTING:
        s->description = "SETH (Hitting Set): Hitting Set requires (2-eps)^n time";
        break;
    default:
        s->description = "Unknown SETH variant";
    }
    return s;
}

void seth_statement_free(SETHStatement* s) { free(s); }

void seth_statement_print(const SETHStatement* s) {
    if (!s) return;
    printf("SETH Statement: %s\n", s->description);
    printf("  epsilon = %.6f\n", s->epsilon);
    printf("  Refutes ETH if false: %s\n",
           s->refutes_eth_if_false ? "yes" : "no");
}

double seth_threshold(int n_vars, int k, double epsilon) {
    /* Compute the SETH threshold for k-SAT: 2^{(1-epsilon)*n}.
     * SETH asserts this is the optimal time for k-SAT as k->inf.
     * Knowledge point: SETH as the CNF-SAT optimality conjecture. */
    (void)k;
    double exponent = (1.0 - epsilon) * n_vars;
    return exp2(exponent);
}

bool seth_would_refute(double exponent_base, int n_vars) {
    /* Determine if a claimed algorithm would refute SETH.
     * An algorithm for CNF-SAT running in c^n with c < 2 refutes SETH.
     * The value c = 2 is the trivial upper bound (enumerate all assignments).
     * Knowledge point: SETH refutation criteria and the base-2 barrier. */
    double seth_bound = exp2((double)n_vars);
    double claimed = pow(exponent_base, (double)n_vars);
    return claimed < seth_bound && exponent_base < 2.0 - 1e-9;
}

double seth_ov_lower_bound(int n) {
    /* SETH-implied lower bound for Orthogonal Vectors: n^2.
     * OV is the canonical SETH-hard problem: under SETH, OV requires
     * quadratic time (n^{2-o(1)}).  Many polynomial-time problems are
     * OV-hard, meaning they require quadratic time under SETH.
     * Knowledge point: OV as the central SETH-hard problem - the
     * "P-analogue" of 3SAT for fine-grained complexity. */
    return (double)n * (double)n;
}

double seth_kdomset_lower_bound(int n, int k) {
    /* SETH-tight lower bound for k-Dominating Set: n^{k-o(1)}.
     * Patrascu & Williams (SODA 2010) proved: for all k>=3, k-DomSet
     * requires n^{k-o(1)} under SETH, and this bound is tight
     * (achievable via the trivial O(n^{k+1}) algorithm).
     * Knowledge point: SETH-tightness and the n^k barrier for DomSet. */
    if (k <= 0) return 1.0;
    return pow((double)n, (double)k);
}

/* =========================================================================
 * Subexponential Time & World Classification (L2, L7, L8)
 *
 * ETH draws a fundamental dividing line in the complexity landscape:
 * the "Algorithmica" world (ETH false) vs. the "ETH World" (ETH true).
 * This section provides tools for classifying algorithmic running times
 * relative to this boundary.
 * ========================================================================= */

bool eth_is_subexponential(double c, double delta) {
    /* Classify a running time T(n) = 2^{c * n^{delta}}.
     * Subexponential iff delta < 1.
     * ETH asserts: for any NP-complete problem, delta cannot be < 1.
     * If a 2^{n^{0.999}} algorithm for 3SAT were found, ETH would be false.
     * Knowledge point: the subexponential/exponential boundary in complexity. */
    (void)c;
    return delta < 1.0;
}

int eth_crossover_point(int n, double fk) {
    /* For FPT algorithms with complexity 2^{f(k)}*n^{O(1)}, find the
     * parameter value k where exponential term overtakes polynomial term.
     * This is the point where the problem transitions from "practically FPT"
     * to "exponential bottleneck" under ETH.
     * Knowledge point: practical significance of ETH for algorithm design. */
    if (n <= 1) return 1;
    for (int k = 1; k <= 100; k++) {
        double exp_term = exp2(fk * k);
        if (exp_term > (double)n * n) return k;
    }
    return 100;
}

ETHWorld eth_classify_world(void) {
    /* Classify the conjectured world based on current complexity-theoretic
     * knowledge. Most researchers operate under the assumption of
     * "ETH World" (ETH true) or even "SETH World".
     *
     * Impagliazzo's five worlds (1995):
     *   Algorithmica: P=NP or NP in BPP
     *   Heuristica:   NP hard worst-case, easy on average
     *   Pessiland:     hard on avg, no one-way functions
     *   Minicrypt:     OWF exist, no public-key crypto
     *   Cryptomania:   public-key cryptography exists
     *
     * ETH World is a refinement of Cryptomania/Minicrypt.
     * Knowledge point: Impagliazzo's five worlds taxonomy and ETH's place. */
    return WORLD_ETH;
}

bool eth_subexp_class(double time_bound, int n) {
    /* Check if a running time belongs to SUBEXP = intersection_{eps>0}
     * DTIME(2^{n^{eps}}).  A function is subexponential if for all eps>0,
     * it eventually grows slower than 2^{n^{eps}}.
     * This is a stricter notion than just 2^{o(n)}.
     * Knowledge point: SUBEXP class definition and its relationship to ETH. */
    if (n <= 0) return true;
    double exponent = log2(time_bound) / (double)n;
    return exponent < sqrt((double)n);
}

/* =========================================================================
 * Sparsification Lemma (L4, L5)
 *
 * The Sparsification Lemma (Impagliazzo, Paturi, Zane 2001) is a
 * cornerstone of ETH theory. It shows that dense k-CNF formulas can
 * be decomposed into a subexponential number of sparse k-CNF formulas.
 * This enables the analysis of s_k (the k-SAT exponential constant)
 * and is essential for proving ETH-based lower bounds for parameterized
 * problems.
 *
 * Reference: Impagliazzo, Paturi, Zane, "Which Problems Have Strongly
 *            Exponential Complexity?", JCSS 63(4):512-530, 2001.
 * ========================================================================= */

SparsificationParams sparsification_compute(int k, double epsilon, int n_vars) {
    /* Compute the sparsification parameters for a k-CNF formula.
     *
     * Sparsification Lemma: For any epsilon>0, every k-CNF formula F
     * can be expressed as the OR of at most 2^{epsilon*n} k-CNF formulas,
     * each having at most c(k,epsilon)*n clauses.
     *
     * The constant c(k,epsilon) grows as (k/epsilon)^{3k} (rough bound).
     * This function computes the parameters used to estimate branching
     * factors in exact exponential algorithms.
     *
     * Knowledge point: Sparsification Lemma (IPZ 2001) - the technical
     * core of ETH-based lower bound proofs. */
    SparsificationParams sp;
    sp.epsilon = epsilon;
    sp.k = k;
    sp.c_ke = pow((double)k / epsilon, 3.0 * (double)k);
    sp.max_clauses = (int)ceil(sp.c_ke * n_vars);
    return sp;
}

uint64_t sparsification_count(int n_vars, double epsilon) {
    /* Number of subformulas after sparsification: ceil(2^{epsilon*n}).
     * Even for modest epsilon (e.g., 0.1) and n=100, this yields
     * 2^10 = 1024 subformulas. For n=1000, it explodes to 2^100.
     * This exponential branching is managed by the fast growth of c(k,eps).
     * Knowledge point: subexponential branching tradeoff in the
     * sparsification lemma - choosing epsilon to balance decomposition. */
    double count = exp2(epsilon * n_vars);
    if (count >= (double)UINT64_MAX) return UINT64_MAX;
    return (uint64_t)ceil(count);
}

/* =========================================================================
 * Status & Implications Printing (L1, L2, L4)
 *
 * Comprehensive reporting functions that summarize the ETH/SETH landscape.
 * ========================================================================= */

void eth_print_status(void) {
    printf("===========================================================\n");
    printf("  Exponential Time Hypothesis (ETH)\n");
    printf("  Status Report -- Impagliazzo & Paturi (1999/2001)\n");
    printf("===========================================================\n\n");

    printf("--- ETH (Original, Weak) ---------------\n");
    printf("  3-SAT is not in DTIME(2^{o(n)})\n");
    printf("  Status:  UNRESOLVED\n");
    printf("  Depends on: P vs NP (unproven)\n");
    printf("  Consensus: Probably true (P != NP widely believed)\n\n");

    printf("--- SETH (Calabro-Impagliazzo-Paturi 2009) ---\n");
    printf("  For all eps>0: CNF-SAT not in DTIME(2^{(1-eps)n})\n");
    printf("  Status:  UNRESOLVED\n");
    printf("  Stronger than ETH (SETH implies ETH)\n");
    printf("  More controversial than ETH\n\n");

    printf("--- Known Exponential Upper Bounds -----\n");
    printf("  3-SAT:   O(1.307^n)  [Hertli 2014, randomized]\n");
    printf("  3-SAT:   O(1.331^n)  [deterministic best known]\n");
    printf("  k-SAT:   O(2^{(1-1/k)n}) [trivial bound]\n");
    printf("  CNF-SAT: O(2^n)      [trivial brute force]\n\n");

    printf("Implications if ETH is true:\n");
    printf("  - P != NP (subsumed)\n");
    printf("  - FPT != W[1] (parameterized analog)\n");
    printf("  - No 2^{o(n)} algorithm for 3SAT, Clique, VC, ...\n");
    printf("  - k-Clique requires n^{Omega(k)} time\n");
}

void eth_print_implications(void) {
    printf("\n=== ETH Implications for Parameterized Complexity ===\n\n");
    printf("--- FPT vs W-hierarchy ---\n");
    printf("  ETH => FPT != W[1]\n");
    printf("  Reference: Downey, Fellows, Stege (1999)\n\n");
    printf("--- Lower Bounds for Canonical Problems ---\n");
    printf("  k-CLIQUE:                   n^{Omega(k)}  under ETH\n");
    printf("  k-DOMINATING SET:           n^{Omega(k)}  under ETH\n");
    printf("  k-VERTEX COVER:             2^{Omega(k)}*n under ETH\n");
    printf("  k-PATH:                     n^{Omega(k)}  under ETH\n");
    printf("  k-INDEPENDENT SET:          n^{Omega(k)}  under ETH\n");
    printf("  k-SET COVER:                n^{Omega(k)}  under ETH\n\n");
    printf("--- SETH-Based Fine-Grained Lower Bounds ---\n");
    printf("  Orthogonal Vectors (OV):    n^{2-o(1)}\n");
    printf("  k-Dominating Set:           n^{k-o(1)} (SETH-tight)\n");
    printf("  Longest Common Subsequence: n^{2-o(1)}\n");
    printf("  Edit Distance:              n^{2-o(1)}\n");
    printf("  Furthest Pair (diameter):   n^{2-o(1)}\n");
}