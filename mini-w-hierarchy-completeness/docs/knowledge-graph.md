# Knowledge Graph — mini-w-hierarchy-completeness

## L1: Definitions
- FPT: Fixed-Parameter Tractable, O(f(k)·n^c)
- W[1], W[2], ..., W[P], XP: W-hierarchy classes
- Weft: structural measure of Boolean circuits (max large ANDs on path)
- t-normalized circuit: NOT only on inputs, AND/OR alternate by layer
- fpt-reduction: (P,k) ≤_fpt (Q,k'), computable in f(k)·n^O(1), k' ≤ g(k)
- Parameterized problem: (instance, parameter) pair

## L2: Core Concepts
- Fixed-parameter tractability: FPT = problems solvable in f(k)·poly(n)
- W-hierarchy: FPT ⊆ W[1] ⊆ W[2] ⊆ ... ⊆ W[P] ⊆ XP
- Hierarchy proper: all containments strict under ETH
- Parameterized intractability: W[1]-hard, W[2]-hard, para-NP-hard
- Circuit characterization: W[t] = problems decidable by weft-t circuits
- Collapse: FPT = W[1] iff ETH fails

## L3: Mathematical Structures
- WCircuit: Boolean circuit with explicit weft annotation
- WGate: gate with weft contribution, depth, level tracking
- KCliqueInstance, KDominatingSetInstance, KVertexCoverInstance...
- ProblemKernel: instance reduced to size bounded by g(k)
- TreeDecomposition: bags of vertices with tree structure
- PerfectHashFamily: k-perfect hash functions for color-coding
- MSOFormula: Monadic Second-Order Logic formula tree

## L4: Fundamental Theorems
- k-CLIQUE is W[1]-complete (Downey & Fellows 1995)
- k-DOMINATING-SET is W[2]-complete (Downey & Fellows 1995)
- W[SAT] = W[P] (Abrahamson, Downey, Fellows 1995)
- Courcelle's Theorem: MSO2 properties FPT for treewidth (Courcelle 1990)
- ETH ⇒ FPT ≠ W[1] (Impagliazzo & Paturi 2001)
- No O(k^{2-ε}) kernel for VC (Dell & van Melkebeek 2010)

## L5: Algorithms/Methods
- Bounded Search Tree: pick edge, branch (O(2^k·n))
- Buss Kernelization: remove high-degree + isolated (O(k²) kernel)
- Crown Reduction: matching + alternating paths (O(3k) kernel)
- Nemhauser-Trotter: LP relaxation + max-flow (O(2k) kernel)
- Color-Coding: random coloring + DP for k-PATH (Alon-Yuster-Zwick 1995)
- Greedy Set Cover: H_n approximation ratio
- Elimination ordering: treewidth upper bound computation

## L6: Canonical Problems
- k-VERTEX-COVER (FPT): BST + kernelization
- k-CLIQUE (W[1]-complete): subset enumeration
- k-INDEPENDENT-SET (W[1]-complete): complement graph reduction
- k-DOMINATING-SET (W[2]-complete): closed neighborhood reduction
- k-SET-COVER (W[2]-complete): greedy approximation
- k-WEIGHTED-SAT (W[P]-complete): weight-k assignment enumeration
- k-PATH (FPT): color-coding algorithm
- k-FEEDBACK-VERTEX-SET (FPT): iterative compression

## L7: Applications
- Network analysis via bounded treewidth
- Approximation algorithms for hard problems
- Random graph generation and structural analysis
- Graph density and degeneracy computation

## L8: Advanced Topics
- Courcelle's Theorem and MSO logic
- Tree decomposition algorithms (nice form conversion)
- Treewidth bounds (min-degree lower, elimination upper)
- MSO model checking (brute-force for small graphs)
- Hamiltonian Path as MSO2 property

## L9: Research Frontiers
- ETH-based lower bounds: k-CLIQUE requires n^{Ω(k)}
- SETH-based lower bounds: stronger n^{k-o(k)} bound
- Parameterized approximation hardness
- Kernelization lower bounds via OR-composition
- Problem classification via W-hierarchy level comparison
