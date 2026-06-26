# mini-fpt-tractability — Knowledge Graph

## L1: Definitions
- ParamInstance: parameterized problem instance (x, k)
- FPTAlgorithmInfo: algorithm with f(k)*poly(n) guarantee
- ProblemKernel: size-g(k) reduced equivalent instance
- BoundedSearchTree: depth-bounded branching exploration

## L2: Core Concepts
- Fixed-Parameter Tractability (FPT)
- Parameterized reduction
- Solution-size parameterization
- Structural parameterization
- Parameterized complexity classes

## L3: Mathematical Structures
- ParamGraph: adjacency matrix + list representation
- VertexCoverSolution, DominatingSetSolution, CliqueSolution
- FPTComplexityReport for runtime analysis

## L4: Fundamental Theorems
- Buss kernel: VC admits O(k^2) kernel
- Nemhauser-Trotter: VC admits 2k vertex kernel
- BST: O(2^k * n) for Vertex Cover
- Downey-Fellows: FPT != W[1] (conditional on ETH)

## L5: Algorithms/Methods
- Bounded Search Tree (BST)
- Buss kernelization
- Nemhauser-Trotter kernelization
- Crown reduction
- Color-coding (Alon-Yuster-Zwick)
- Iterative compression

## L6: Canonical Problems
- Vertex Cover (FPT)
- Dominating Set (W[2]-complete)
- Clique (W[1]-complete)
- Feedback Vertex Set (FPT)
- Independent Set (W[1]-complete)

## L7: Applications
- SAT solving parameterized by treewidth
- Social network analysis (k-clique detection)
- Computational biology (SNP analysis via VC)

## L8: Advanced Topics
- Treewidth-based DP
- ETH lower bounds for FPT
- Sunflower lemma kernelization
- Polynomial kernel lower bounds

## L9: Research Frontiers
- Meta-kernelization (Bodlaender et al.)
- Lossy kernelization
- Turing kernelization
- Parameterized approximation