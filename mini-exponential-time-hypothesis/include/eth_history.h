#ifndef ETH_HISTORY_H
#define ETH_HISTORY_H

/*
 * eth_history.h — Historical development & structural taxonomy of ETH/SETH
 *
 * Tracks the evolution of the Exponential Time Hypothesis from its
 * origins in Impagliazzo & Paturi (1999) through modern fine-grained
 * complexity.
 *
 * Reference: Impagliazzo, Paturi, Zane, "Which Problems Have Strongly
 *            Exponential Complexity?", JCSS 63(4):512-530, 2001.
 *
 * Knowledge Coverage:
 *   L1 - Chronology of key ETH papers and results
 *   L2 - Structural complexity consequences
 *   L8 - Advanced topics: non-black-box lower bounds
 *   L9 - Research frontiers: NSETH, #ETH, Gap-ETH
 */

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * L1: Key historical milestones
 * ------------------------------------------------------------------------- */

/** A milestone in the development of ETH/SETH theory. */
typedef struct {
    int    year;
    char*  authors;
    char*  title;
    char*  result_summary;   /* what was proved */
    bool   is_breakthrough;   /* major advancement */
} ETHMilestone;

/* ---------------------------------------------------------------------------
 * L8/L9: Variants and extensions of ETH
 * ------------------------------------------------------------------------- */

/**
 * #ETH (Counting ETH): #3SAT requires 2^{Ω(n)} time.
 * (Dell et al. 2014, ACM Trans. Algorithms)
 *
 * Stronger than ETH: counting is at least as hard as decision.
 * #ETH ⇒ no 2^{o(n)} algorithm for #3SAT enumerating all solutions.
 */
typedef struct {
    bool  holds;
    double alpha;        /* counting exponent: #3SAT ∈ TIME(2^{α·n}) ⇒ α≥δ */
    char* consequence;
} CountingETH;

/**
 * NSETH (Nondeterministic SETH): For all ε>0, there exists k such that
 * the tautology problem for k-DNF cannot be solved in
 * nondeterministic time 2^{(1-ε)n}.
 *
 * Introduced by Carmosino et al. (ITCS 2016).
 * NSETH ⇒ no non-uniform circuits for CNF-SAT with nontrivial savings.
 */
typedef struct {
    bool  holds;
    double epsilon;
    char* implication;
} NondeterministicSETH;

/**
 * Randomized ETH (rETH): 3SAT requires 2^{Ω(n)} time even for
 * randomized algorithms with bounded error.
 *
 * rETH ⇒ derandomization of certain subclasses is hard.
 */
typedef struct {
    bool  holds;
    bool  two_sided_error;   /* false = one-sided error (RP-type) */
    double alpha_min;
} RandomizedETH;

/**
 * ETH taxonomy: all variants and their relationships.
 *
 *   NSETH ⇒ SETH ⇒ ETH ⇒ ETH_weak
 *                rETH ?
 *                #ETH ⇒ ETH
 *                Gap-ETH ⇒ ETH
 *
 * Diagram of implications between ETH variants.
 */
typedef enum {
    ETHV_ORIGINAL,    /* Impagliazzo-Paturi 1999: 3SAT ∉ SUBEXP */
    ETHV_STRONG,      /* ∃α>0: 3SAT ∉ DTIME(2^{α·n})        */
    ETHV_SETH,        /* CNF-SAT ∉ DTIME(2^{(1-ε)n}) ∀ε>0   */
    ETHV_NSETH,       /* Nondeterministic SETH                */
    ETHV_COUNTING,    /* #ETH: counting 3SAT exp-hard         */
    ETHV_GAP,         /* Gap-ETH: distinguishing requires exp */
    ETHV_RANDOMIZED,  /* rETH: randomized lower bounds        */
    ETHV_PARAM        /* Parameterized ETH: FPT≠W[1]          */
} ETHTaxon;

/** A comprehensive taxonomy entry. */
typedef struct {
    ETHTaxon   variant;
    bool       is_stronger_than_eth;  /* this variant ⇒ ETH */
    bool       is_implied_by_eth;     /* ETH ⇒ this variant */
    const char* introduced_by;        /* paper reference */
    int        year_introduced;
} ETHTaxonomyEntry;

/* =========================================================================
 * API
 * ========================================================================= */

/** Create a milestone record. */
ETHMilestone* eth_milestone_create(int year, const char* authors,
                                    const char* title, const char* summary,
                                    bool breakthrough);

void eth_milestone_free(ETHMilestone* m);
void eth_milestone_print(const ETHMilestone* m);

/** Print complete historical timeline of ETH development. */
void eth_print_timeline(void);

/** Create a taxonomy entry. */
ETHTaxonomyEntry* eth_taxonomy_create(ETHTaxon variant,
                                       bool stronger, bool implied,
                                       const char* by, int year);

void eth_taxonomy_free(ETHTaxonomyEntry* e);
void eth_taxonomy_print(const ETHTaxonomyEntry* e);

/** Print complete ETH taxonomy with implication diagram. */
void eth_print_taxonomy(void);

/** Create a Counting ETH statement. */
CountingETH* counting_eth_create(bool holds, double alpha, const char* consequence);

void counting_eth_free(CountingETH* ce);
void counting_eth_print(const CountingETH* ce);

/** Check if a #3SAT algorithm violates #ETH. */
bool counting_eth_violates(double time_exp, int n_vars, int n_clauses);

/** Create NSETH statement. */
NondeterministicSETH* nseth_create(bool holds, double epsilon);

void nseth_free(NondeterministicSETH* ns);
void nseth_print(const NondeterministicSETH* ns);

/** Create rETH statement. */
RandomizedETH* reth_create(bool holds, bool two_sided, double alpha);

void reth_free(RandomizedETH* re);
void reth_print(const RandomizedETH* re);

/** Verify consistency: display all known implications among ETH variants. */
void eth_verify_implications(void);

#endif /* ETH_HISTORY_H */
