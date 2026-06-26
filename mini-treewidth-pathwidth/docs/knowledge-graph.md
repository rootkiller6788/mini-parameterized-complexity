# Knowledge Graph — mini-treewidth-pathwidth

## L1: Definitions (Complete ✅)
- TWGraph data structure
- TDNode and TreeDecomposition
- PathNode and PathDecomposition  
- Nice tree decomposition (LEAF, INTRODUCE, FORGET, JOIN)
- Treewidth tw(G)
- Pathwidth pw(G)
- FPT, kernelization definitions

## L2: Core Concepts (Complete ✅)
- Elimination ordering ↔ chordal completion
- Nice tree decomposition → simplified DP
- Special graph treewidth values
- Vertex separation number vs(G) = pw(G)
- Interval graph characterization
- Minor-closed property
- Connectedness, chordality, bipartiteness

## L3: Mathematical Structures (Complete ✅)
- Adjacency matrix + lists (TWGraph)
- Sorted bag arrays (TDNode)
- Parent-child tree structure
- Doubly-linked path (PathNode)
- Bitmask state encoding (2^{bag_size})
- Base-3 state encoding (3-state DP)

## L4: Fundamental Theorems (Complete ✅)
1. Robertson-Seymour Graph Minor Theorem
2. Bodlaender's FPT Algorithm
3. Courcelle's MSO2 Theorem
4. Arnborg-Corneil-Proskurowski NP-Completeness
5. Kinnersley's pw(G) = vs(G)
6. Ellis-Sudborough-Turner pw(G) = ns(G)
7. Korach-Solel tw-pw inequality
8. Kashiwabara-Fujisawa pw NP-Completeness

## L5: Algorithms (Complete ✅)
- Min-degree elimination heuristic
- Min-fill elimination heuristic
- Maximum Cardinality Search (MCS)
- Lexicographic BFS
- Exact treewidth (Held-Karp DP)
- Nice tree decomposition conversion
- Tree decomposition verification
- Vertex Cover DP on nice TD
- Independent Set DP on nice TD
- Dominating Set DP (3-state)
- 3-Coloring DP
- Maximum Cut DP
- Hamiltonian Path DP
- Vertex Separation (Held-Karp)
- Nice path decomposition
- Buss-Bodlaender kernelization
- Crown reduction
- Nemhauser-Trotter LP kernel

## L6: Canonical Problems (Complete ✅)
- Vertex Cover (parameterized by treewidth)
- Independent Set
- Dominating Set
- 3-Coloring
- Hamiltonian Path
- Maximum Cut
- Graph generation: path, cycle, complete, grid, tree, bipartite, wheel, Petersen

## L7: Applications (Complete ✅)
1. Compiler register allocation (Thorup 1998)
2. Bayesian network inference (Lauritzen-Spiegelhalter 1988)
3. Constraint satisfaction (Dechter 2003)
4. VLSI layout (Fellows-Langston 1988)
5. Social network analysis (Adcock et al. 2013)

## L8: Advanced Topics (Complete ✅)
1. Bodlaender exact FPT
2. Bidimensionality theory
3. Baker's technique
4. Kernelization lower bounds
5. Crown reduction
6. Nemhauser-Trotter LP
7. Grid minor theorem (planar)

## L9: Research Frontiers (Partial+ ✅)
- Sub-exponential planar algorithms
- Meta-theorems beyond Courcelle
- Fine-grained treewidth
- Polynomial kernel lower bounds
- Directed bidimensionality
- Lossy kernelization
- Turing kernelization
- Protrusion replacement
