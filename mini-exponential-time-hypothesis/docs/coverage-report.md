# Coverage Report — mini-exponential-time-hypothesis

## Summary

| Level | Name | Status | Score | Evidence |
|-------|------|--------|-------|---------|
| **L1** | Definitions | **COMPLETE** | 2 | 20+ C structs/enums; CNF, Clause, Assignment, ETH variants, SETH variants, W-hierarchy, OV, HittingSet, Gap-ETH, #ETH, NSETH, rETH |
| **L2** | Core Concepts | **COMPLETE** | 2 | Subexponential classification, world taxonomy, FPT tractability, kernelization, iterative compression, fine-grained complexity concepts |
| **L3** | Math Structures | **COMPLETE** | 2 | CNF formula, clause, literal, partial assignment, Graph (matrix+list), binary vectors, reduction chains |
| **L4** | Fundamental Laws | **COMPLETE** | 2 | ETH, SETH, Sparsification Lemma, ETH⇒FPT≠W[1], s_k convergence, SETH⇒OV, SETH⇒k-DomSet, Gap-ETH |
| **L5** | Algorithms | **COMPLETE** | 2 | 13+ algorithms: brute-force SAT, DPLL (unit prop + pure literal), #SAT counting, VC bounded search tree, k-Clique enumeration, VC kernelization, FVS compression, OV brute force, ETH lower bound computation |
| **L6** | Canonical Problems | **COMPLETE** | 2 | 8 problems: 3-SAT, CNF-SAT, k-Clique, Vertex Cover, k-DomSet, OV, Hitting Set, Subset Sum |
| **L7** | Applications | **COMPLETE** | 2 | 5 applications: SAT solving, parameterized algorithm design, fine-grained optimality, approximation limits, world classification |
| **L8** | Advanced Topics | **COMPLETE** | 2 | 6 topics: Sparsification Lemma, exact algorithm records, Gap-ETH, NSETH, #ETH, rETH |
| **L9** | Research Frontiers | **PARTIAL** | 1 | Documented: NSETH vs circuits, quantum ETH, average-case ETH, taxonomy consistency, Gap-ETH vs PCP |

**Total Score: 17/18**

## Detailed Assessment

### L1: Definitions — COMPLETE (2/2)
- 20+ independent type definitions across 5 header files
- All core SAT, ETH, SETH, FPT, and fine-grained complexity concepts have C typedef/struct/enum
- Assignment struct properly distinguishes unset/true/false via separate `assigned` array

### L2: Core Concepts — COMPLETE (2/2)
- Subexponential vs. exponential boundary: `eth_is_subexponential()`
- FPT tractability concept with W-hierarchy classification
- Kernelization concept: Buss kernel for VC
- Iterative compression: FVS algorithm
- World taxonomy: Impagliazzo's five worlds + ETH World

### L3: Mathematical Structures — COMPLETE (2/2)
- CNF formula structure with dynamic clause arrays
- Boolean assignment as partial function
- Graph with dual representation (matrix + list)
- Sparse CNF via sparsification parameters
- Binary vector sets for OV problem

### L4: Fundamental Laws — COMPLETE (2/2)
- ETH formally stated, parameterized, and computed
- SETH with all major variants
- Sparsification Lemma parameters computed
- ETH→FPT≠W[1] consistency checked
- s_k sequence behavior verified
- SETH→OV and SETH→k-DomSet lower bounds
- Gap-ETH implications for approximation

### L5: Algorithms — COMPLETE (2/2)
- 2 SAT solvers (brute force + DPLL)
- #SAT counter
- 3 FPT algorithms (VC bounded search, VC kernel, FVS compression)
- 1 W[1]-hard algorithm (k-Clique enumeration)
- OV solver
- Lower bound computation functions
- All with documented time complexity

### L6: Canonical Problems — COMPLETE (2/2)
- 8 parameterized/NP-complete problems with instances and solvers
- ETH/SETH status annotated for each
- Standard NP-completeness reductions present (3SAT→Clique, Clique→VC, 3SAT→SubsetSum)

### L7: Applications — COMPLETE (2/2)
- SAT solving (DPLL as foundation of modern CDCL)
- Parameterized algorithm design guided by ETH
- Fine-grained optimality verification
- Approximation hardness via Gap-ETH
- Complexity-theoretic world classification

### L8: Advanced Topics — COMPLETE (2/2)
- Sparsification Lemma implementation
- 30-year history of exact 3SAT algorithms
- Gap-ETH formalization
- NSETH with circuit lower bound implications
- #ETH for counting complexity
- rETH for randomized hardness

### L9: Research Frontiers — PARTIAL (1/2)
- NSETH vs constructive circuit lower bounds documented
- Quantum ETH mentioned
- Average-case ETH noted
- ETH variant consistency verified
- Not implemented: quantum algorithms, meta-complexity connections
