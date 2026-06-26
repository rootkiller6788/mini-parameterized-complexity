# Knowledge Graph — mini-exponential-time-hypothesis

## L1: Definitions

| Knowledge Point | C Implementation | Lean Formalization |
|----------------|-----------------|-------------------|
| CNF Formula | `CNFFormula` struct in `eth.h` | — |
| Clause | `Clause` struct in `eth.h` | — |
| Literal | `typedef int Literal` in `eth.h` | — |
| Boolean Assignment | `Assignment` struct with `assigned` tracking | — |
| ETH Variants | `ETHVariant` enum (STRONG, WEAK, CLIQUE, FPT, EXACT) | — |
| SETH Variants | `SETHVariant` enum (STANDARD, CNFSAT, OV, HITTING) | — |
| Parameterized Problem | `ParamInstance`, `ParamProblem` in `eth_params.h` | — |
| W-Hierarchy Levels | `WHierarchyLevel` enum (FPT through XP) | — |
| ETH World Classification | `ETHWorld` enum | — |
| Fine-Grained Reduction | `FineGrainReduction` struct | — |
| OV Problem Instance | `OVInstance` struct | — |
| Hitting Set Instance | `HittingSetInstance` struct | — |
| Gap-ETH Statement | `GapETHStatement` struct | — |
| Exact Algorithm Record | `ExactAlgorithmRecord` struct | — |
| ETH Milestone | `ETHMilestone` struct | — |
| ETH Taxonomy | `ETHTaxonomyEntry`, `ETHTaxon` enum | — |
| Counting ETH | `CountingETH` struct | — |
| Nondeterministic SETH | `NondeterministicSETH` struct | — |
| Randomized ETH | `RandomizedETH` struct | — |
| Sparsification Parameters | `SparsificationParams` struct | — |

## L2: Core Concepts

| Knowledge Point | Implementation |
|----------------|---------------|
| Subexponential Time | `eth_is_subexponential()` |
| Exponential vs. Polynomial | `eth_crossover_point()` |
| SUBEXP Class | `eth_subexp_class()` |
| Algorithmica vs ETH World | `eth_classify_world()` |
| Fine-Grained Complexity | Reduction chain analysis |
| SETH-Hardness | SETH-hardness table |
| FPT Tractability | W-hierarchy classification |
| Kernelization | `vertex_cover_kernelize()` |
| Iterative Compression | `fvs_iterative_compression()` |

## L3: Mathematical Structures

| Knowledge Point | C Type / Function |
|----------------|------------------|
| CNF Formula (conjunction of clauses) | `CNFFormula` |
| Clause (disjunction of literals) | `Clause` |
| Boolean Assignment (partial function) | `Assignment` with `assigned[]` |
| Undirected Graph (dense + sparse) | `Graph` with adjacency matrix + list |
| Sparse CNF (after sparsification) | `SparsificationParams` |
| Reduction Chain | `ReductionChain` |
| Binary Vectors (OV problem) | 2D integer arrays |

## L4: Fundamental Laws

| Theorem / Law | C Verification | Documentation |
|--------------|---------------|---------------|
| ETH (Impagliazzo-Paturi 1999) | `eth_lower_bound_3sat()`, `eth_statement_create()` | Code comments + README |
| SETH (Calabro-Impagliazzo-Paturi 2009) | `seth_threshold()`, `seth_statement_create()` | Code comments + README |
| Sparsification Lemma (IPZ 2001) | `sparsification_compute()`, `sparsification_count()` | Theorem stated in code |
| ETH ⇒ FPT ≠ W[1] | `eth_fpt_consistency()`, `wh_classify()` | Downey-Fellows 1999 |
| s_k Convergence (lim s_k = 1) | `eth_lower_bound_ksat()` | IPZ 2001 |
| ETH ⇒ no 2^{o(k)} for k-Clique | `eth_lower_bound_kclique()` | Parameterized consequence |
| SETH ⇒ OV n^{2-o(1)} | `seth_ov_lower_bound()` | Williams 2005 |
| SETH ⇒ k-DomSet n^{k-o(1)} | `seth_kdomset_lower_bound()` | Patrascu-Williams 2010 |
| Gap-ETH ⇒ Approximation Hardness | `gap_eth_violates()`, `gap_eth_clique_hardness()` | Manurangsi-Raghavendra 2016 |

## L5: Algorithms/Methods

| Algorithm | Implementation | Complexity |
|-----------|---------------|------------|
| Brute Force SAT Enumeration | `sat_brute_force()` | O(2^n · |F|) |
| #SAT Counting | `sat_count_brute_force()` | O(2^n · |F|) |
| DPLL SAT Solver | `sat_dpll()`, `dpll_recursive()` | O(2^n) worst case |
| Unit Propagation | `dpll_find_unit()` | O(|F|) per round |
| Pure Literal Elimination | `dpll_pure_literal_assign()` | O(|F|) |
| VC Bounded Search Tree | `vertex_cover_fpt()` | O(2^k · m) |
| k-Clique Enumeration | `kclique_brute_force()` | O(n^k) (NOT FPT) |
| VC Kernelization (Buss) | `vertex_cover_kernelize()` | O(k^2) kernel |
| FVS Iterative Compression | `fvs_iterative_compression()` | O(3^k · n^2) |
| OV Brute Force | `ov_solve_bruteforce()` | O(n^2 · d) |
| ETH Lower Bound Computation | `eth_lower_bound_*()` | O(1) |
| Random k-SAT Generation | `cnf_random()` | O(m · k) |
| Complement Graph | `graph_complement()` | O(n^2) |

## L6: Canonical Problems

| Problem | Instance in Code | Solver | ETH Status |
|---------|-----------------|--------|-----------|
| 3-SAT | CNF with k=3 | `sat_brute_force()`, `sat_dpll()` | ETH: 2^{Ω(n)} |
| CNF-SAT | General CNF | `sat_dpll()` | SETH: 2^{(1-ε)n} |
| k-Clique | `Graph` with k | `kclique_brute_force()` | W[1]-complete, n^{Ω(k)} |
| Vertex Cover | `Graph` with k | `vertex_cover_fpt()` | FPT, 2^{Ω(k)} |
| k-Dominating Set | Graph with k | via SETH lower bound | W[2]-complete |
| Orthogonal Vectors | `OVInstance` | `ov_solve_bruteforce()` | SETH: n^{2-o(1)} |
| Hitting Set | `HittingSetInstance` | ETH lower bound check | W[2]-complete |
| Subset Sum | Reduction target | `reduce_3sat_to_subset_sum()` | Weakly NP-hard |

## L7: Applications

| Application | Implementation |
|------------|---------------|
| SAT Solving in Practice (DPLL) | `sat_dpll()` — ancestor of CDCL solvers |
| Parameterized Algorithm Design | FPT algorithms guided by ETH lower bounds |
| Fine-Grained Algorithm Optimality | SETH-tightness verification via `seth_tightness_ov()` |
| Approximation Algorithm Limits | Gap-ETH inapproximability table |
| Complexity-Theoretic World Classification | `eth_classify_world()` — Impagliazzo's five worlds |

## L8: Advanced Topics

| Topic | Implementation |
|-------|---------------|
| Sparsification Lemma | `sparsification_compute()` — technical core of ETH proofs |
| Exact Exponential Algorithm Evolution | `exact_algo_record_*()` — 30-year 3SAT constant race |
| Gap-ETH | `gap_eth_*()` — approximation hardness in subexp time |
| NSETH | `nseth_*()` — nondeterministic SETH |
| #ETH (Counting ETH) | `counting_eth_*()` — exponential hardness of #SAT |
| Randomized ETH | `reth_*()` — randomized lower bounds |

## L9: Research Frontiers

| Topic | Status |
|-------|--------|
| NSETH vs. Circuit Lower Bounds | Documented in `nseth_print()` |
| Quantum ETH | Mentioned in historical timeline |
| Average-Case ETH | Mentioned in research directions |
| ETH Taxonomy Consistency | `eth_verify_implications()` |
| Gap-ETH vs. PCP Theorem | Documented in gap-eth analysis |
