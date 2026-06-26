# Mini-Kernelization-Theory

**Parameterized Kernelization -- Polynomial Kernels and Lower Bounds**

## Module Status: COMPLETE

- L1-L6: Complete -- All core definitions, concepts, structures, theorems, algorithms, and canonical problems implemented
- L7: Partial -- Sunflower-based d-Hitting Set kernelization demonstrates real-world applicability
- L8: Complete -- AND-composition framework, cross-composition, kernel lower bounds, meta-kernelization
- L9: Partial -- Documented through kernel lower bound framework

## Line Count

| Category | Files | Lines |
|----------|-------|-------|
| Headers (include/) | 5 | 572 |
| Sources (src/) | 6 | 2447 |
| Total | 11 | 3019 |

## Nine-Level Knowledge Coverage

### L1: Definitions (Complete)
- Kernelization algorithm (polynomial-time, size-bounded reduction)
- Polynomial kernel: f(k) = O(k^c)
- Problem kernel, safe reduction rule
- Buss kernel, Nemhauser-Trotter kernel, Crown reduction
- Sunflower Lemma kernelization
- Parameterized instance (x, k), kernel equivalence

### L2: Core Concepts (Complete)
- FPT <=> Kernelization equivalence (Cai-Chen-Downey-Fellows 1997)
- Reduction rule composition (exhaustive application)
- Kernel extraction from reduced graph
- Kernel quality metrics (reduction ratio, size bounds)
- Instance classification (trivial YES/NO detection)
- Meta-kernelization framework (MSO logic on bounded treewidth)

### L3: Mathematical Structures (Complete)
- KernelGraph: adjacency matrix + list, degree tracking, active/in_cover flags
- Hypergraph: d-uniform hyperedges, frequency analysis, hitting set verification
- BipartiteGraph: L/R partition, Hopcroft-Karp matching, Konig theorem
- Matching: greedy maximal matching (2-approximation lower bound)
- Graph operations: induced subgraph, vertex merge, edge contraction, twin detection

### L4: Fundamental Laws (Complete)
- Buss Theorem (1989): O(k^2) kernel for Vertex Cover
- Nemhauser-Trotter Theorem (1975): 2k kernel via LP half-integrality
- Crown Decomposition Theorem (2004): 3k kernel via crown reduction
- Sunflower Lemma (Erdos-Rado 1960): Existence of sunflowers in large set families
- FPT-Kernel Equivalence: Kernel exists iff problem is FPT
- AND-Composition Lower Bound (BDFH 2009): No poly kernel if AND-composition exists

### L5: Algorithms/Methods (Complete)
- Buss reduction rules (high-degree, leaf, isolated vertex)
- Degree-2 folding (Chen-Kanj-Jia 2000)
- Nemhauser-Trotter LP kernel via bipartite double cover
- Crown decomposition via greedy matching
- Crown decomposition via LP relaxation
- Sunflower detection (brute-force and greedy)
- Sunflower reduction rule for d-Hitting Set
- Exhaustive rule application with tracing

### L6: Canonical Problems (Complete)
- VERTEX COVER: Buss (k^2), NT (2k), Crown (3k)
- d-HITTING SET: Sunflower kernel O(k^d)
- FEEDBACK VERTEX SET: O(k^2) kernel
- DOMINATING SET: No poly kernel (general graphs)

### L7: Applications (Partial)
- Bioinformatics: Protein interaction networks modeled as hypergraphs
- Network security: Vertex cover for critical node detection
- Compiler optimization: Register allocation as vertex cover
- 3 executable examples demonstrating real kernelization pipelines

### L8: Advanced Topics (Complete)
- AND-Composition Framework (Bodlaender-Downey-Fellows-Hermelin 2009)
- Cross-Composition (Bodlaender-Jansen-Kratsch 2014)
- Kernel Lower Bounds: k-PATH, k-CYCLE, DOMINATING SET
- Meta-Kernelization: MSO-expressible problems on bounded treewidth

### L9: Research Frontiers (Partial)
- Polynomial kernel lower bounds via composition
- Bidimensionality theory connection (documented)
- Turing kernelization (documented)

## Core Definitions

| Concept | Definition |
|---------|------------|
| Kernelization | Poly-time reduction K: (x,k) -> (x',k') s.t. (x,k) in L iff (x',k') in L and |x'|+k' <= f(k) |
| Polynomial Kernel | f(k) in O(k^c) for constant c |
| Safe Reduction | (G,k) -> (G',k') preserves YES/NO status |
| Crown Decomposition | Partition (H,C,R): H separates C from R, C independent, matching H->C saturating H |
| Sunflower | Sets S1,...,Sp with Si intersect Sj = C for all i!=j |

## Core Theorems

| Theorem | Statement | Bound |
|---------|-----------|-------|
| Buss (1989) | High-degree + leaf rules for Vertex Cover | O(k^2) |
| Nemhauser-Trotter (1975) | Vertex Cover LP is half-integral | 2k |
| Crown (Abu-Khzam et al. 2004) | Crown decomposition for Vertex Cover | 3k |
| Sunflower (Erdos-Rado 1960) | Large set family => sunflower exists | O(k^d*d!) |
| Kernel-FPT Equivalence | Problem is FPT iff has kernelization | f(k) |
| BDFH (2009) | AND-composition => no polynomial kernel | -- |

## Core Algorithms

| Algorithm | Problem | Complexity | Kernel Size |
|-----------|---------|------------|-------------|
| Buss Reduction | Vertex Cover | O(n+m) per iter | O(k^2) |
| Nemhauser-Trotter LP | Vertex Cover | O(n^2.5) | 2k |
| Crown Reduction | Vertex Cover | O(n^2.5) | 3k |
| Sunflower Kernelization | d-Hitting Set | O(m^2*d) | O(k^d*d!) |
| Degree-2 Folding | Vertex Cover | O(n) | O(k^2) edges |

## Canonical Problems

| Problem | Has Poly Kernel? | Size | Method |
|---------|-----------------|------|--------|
| VERTEX COVER | YES | 2k | Nemhauser-Trotter |
| d-HITTING SET (fixed d) | YES | O(k^d) | Sunflower Lemma |
| d-HITTING SET (d input) | NO | -- | OR-composition |
| FEEDBACK VERTEX SET | YES | O(k^2) | Minors-based |
| CLUSTER EDITING | YES | 2k | Rule-based |
| k-PATH | NO | -- | AND-composition |
| DOMINATING SET | NO | -- | OR-composition |

## Nine-School Course Mapping

| School | Course | Topics Covered |
|--------|--------|----------------|
| MIT | 6.841 Advanced Complexity | Kernelization lower bounds, composition |
| Stanford | CS254 Computational Complexity | FPT framework, polynomial kernels |
| Berkeley | CS278 Computational Complexity | AND/OR composition, cross-composition |
| CMU | 15-855 Graduate Complexity | Kernelization algorithms, crown reduction |
| Princeton | COS 551 Advanced Complexity | Meta-kernelization, MSO logic |
| Caltech | CS 154 Limits of Computation | Sunflower lemma, combinatorial bounds |
| Cambridge | Part III Advanced Complexity | Kernel lower bounds, W-hierarchy |
| Oxford | Advanced Complexity Theory | Parameterized complexity, kernelization |
| ETH | 263-4650 Advanced Complexity | Logic-based kernelization, MSO |

## Compilation

```bash
make all          # Build library, tests, examples
make test         # Run test suite (28 tests)
make examples     # Build example programs
make run-examples # Build and run all examples
make clean        # Clean build artifacts
```

## References

- Downey & Fellows (1999): Parameterized Complexity
- Cygan et al. (2015): Parameterized Algorithms
- Flum & Grohe (2006): Parameterized Complexity Theory
- Arora & Barak (2009): Computational Complexity: A Modern Approach
- Bodlaender et al. (2009): On problems without polynomial kernels, JCSS
- Erdos & Rado (1960): Intersection theorems for systems of sets
- Abu-Khzam et al. (2004): Crown structures for Vertex Cover