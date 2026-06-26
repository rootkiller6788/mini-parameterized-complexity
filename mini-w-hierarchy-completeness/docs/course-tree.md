# Course Prerequisite Tree — mini-w-hierarchy-completeness

## Prerequisites
This module depends on the following knowledge:

### Required
1. **mini-complexity-foundations** — Basic complexity classes (P, NP, PSPACE)
2. **mini-reductions-completeness** — Polynomial-time reductions, NP-completeness
3. **mini-boolean-circuits-model** — Boolean circuit model of computation

### Recommended
4. **mini-parameterized-complexity** — Basic parameterized complexity concepts
5. **mini-treewidth** — Tree decomposition algorithms (for Courcelle's theorem)
6. **mini-approximation-algorithms** — Approximation hardness concepts

## Dependency Graph
```
mini-complexity-foundations
  ├── mini-p-np-np-completeness
  │     └── mini-reductions-completeness
  │           └── mini-w-hierarchy-completeness  ← THIS MODULE
  ├── mini-boolean-circuits-model
  │     └── mini-w-hierarchy-completeness  ← THIS MODULE
  └── mini-parameterized-complexity
        └── mini-w-hierarchy-completeness  ← THIS MODULE
```

## What This Module Enables
- **mini-pcp-theorem** — Parameterized inapproximability
- **mini-fine-grained-complexity** — ETH/SETH-based lower bounds
- **mini-parameterized-algorithms** — Advanced FPT techniques
- **mini-descriptive-complexity** — MSO logic and Courcelle applications

## Knowledge Flow
1. Start: Basic complexity (P, NP) → reductions → completeness
2. Add: Circuit model → weft concept → W-hierarchy definition
3. Add: Parameterized problems → FPT vs W[1] vs W[2]
4. Core: Completeness proofs for canonical problems
5. Extend: MSO logic → Courcelle → treewidth-FPT
6. Frontier: ETH/SETH → lower bounds → kernel lower bounds
