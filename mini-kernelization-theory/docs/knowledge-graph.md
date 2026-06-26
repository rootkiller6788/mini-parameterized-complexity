# Knowledge Graph — Mini-Kernelization-Theory

## L1: Definitions (Complete)
- Kernelization algorithm (polynomial-time reduction to size-bounded equivalent instance)
- Polynomial kernel (size bound f(k) = O(k^c))
- Problem kernel (output of kernelization)
- Safe reduction rule (YES/NO preserving transformation)
- Parameterized problem (L, kappa): decision problem with parameter
- Fixed-Parameter Tractability (FPT): solvable in f(k)*poly(n) time
- Buss kernel (high-degree + clean-up rules)
- Nemhauser-Trotter kernel (LP-based optimal kernel)
- Crown decomposition (H, C, R partition)
- Sunflower lemma (Erdos-Rado combinatorial result)

## L2: Core Concepts (Complete)
- FPT <=> Kernelization equivalence theorem
- Reduction rule priority and ordering
- Exhaustive rule application (fixed-point computation)
- Kernel extraction (compact remaining active vertices)
- Kernel quality metrics (reduction ratio)
- Instance pre-processing (trivial YES/NO detection)
- Reduction rule trace analysis
- Meta-kernelization (logic-based unified framework)
- Polynomial parameter transformations
- Kernelization lower bound framework

## L3: Mathematical Structures (Complete)
- KernelGraph: adjacency matrix + list, degree vector, active/in_cover flags, vertex labels/weights
- Hypergraph: universe V, hyperedges E (subsets of V), frequency analysis
- BipartiteGraph: left/right partition, adjacency matrix, degree tracking
- Matching: greedy maximal matching, Hopcroft-Karp maximum matching
- Sunflower: core C, petals P_i (pairwise intersection = C)
- CrownDecomposition: head H, crown C, rest R, matching H->C
- CompositionWitness: AND/OR composition evidence
- CrossComposition: NP-hard -> parameterized problem reduction
- ReductionTrace: sequential rule application record
- KernelPipeline: end-to-end kernelization workflow

## L4: Fundamental Laws (Complete)
- Buss Kernel Theorem: O(k^2) bound via high-degree + clean-up
- Nemhauser-Trotter Theorem: 2k bound via LP half-integrality
- Crown Decomposition Theorem: 3k bound via matching
- Sunflower Lemma: |F| > s!(d-1)^s => sunflower with s+1 petals
- Kernel-FPT Equivalence: FPT iff kernelization exists
- AND-Composition Theorem: AND-comp => no poly kernel (unless NP in coNP/poly)
- Cross-Composition Theorem: cross-comp => no poly kernel
- Konig Theorem: min VC = max matching in bipartite graphs

## L5: Algorithms/Methods (Complete)
- Buss high-degree rule: deg(v) > k => v in cover
- Buss leaf rule: deg(v) = 1 => take neighbor
- Isolated vertex removal: deg(v) = 0 => delete
- Degree-2 folding (Chen-Kanj-Jia): triangle/non-triangle cases
- Nemhauser-Trotter LP solve: bipartite double cover + Hopcroft-Karp
- Crown find via LP: partition by LP value (0, 1/2, 1)
- Crown find via greedy matching: BFS from unmatched vertices
- Sunflower find (brute force): enumerate triples
- Sunflower find (greedy): find common intersection, extend
- Exhaustive rule engine: priority-ordered iteration to fixed point

## L6: Canonical Problems (Complete)
- VERTEX COVER: Buss kernel (k^2), NT kernel (2k), Crown kernel (3k)
- d-HITTING SET: Sunflower kernel (O(k^d) for fixed d)
- FEEDBACK VERTEX SET: Minors-based kernel (O(k^2))
- CLUSTER EDITING: Rule-based kernel (2k)
- DOMINATING SET: No polynomial kernel on general graphs
- k-PATH: No polynomial kernel (AND-composition)
- k-CYCLE: No polynomial kernel (AND-composition)

## L7: Applications (Partial)
- Bioinformatics: Protein interaction networks as hypergraphs (d-Hitting Set)
- Network security: Critical node detection via Vertex Cover
- Compiler optimization: Register allocation as vertex cover
- Example pipelines: Buss kernel, NT vs Crown comparison, Sunflower kernel

## L8: Advanced Topics (Complete)
- AND-Composition: t instances -> 1, poly(k+log t) parameter
- Cross-Composition: NP-hard Q -> parameterized L
- Polynomial kernel lower bounds: proofs via composition
- Meta-kernelization: MSO logic on bounded treewidth graphs
- Bodlaender-Fomin-Lokshtanov meta-theorem (FOCS 2009)
- Known results: k-PATH, k-CYCLE, DS general = NO poly kernel

## L9: Research Frontiers (Partial)
- Polynomial kernel lower bounds via composition (active area)
- Bidimensionality theory for kernelization on planar graphs
- Turing kernelization (polynomial-size search trees)
- Lossy kernelization (approximate kernelization)
- Kernelization for directed graphs