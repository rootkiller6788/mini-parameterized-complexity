# Course Tree — Kernel Lower Bounds

## Prerequisite Dependency Tree

```
Computability Theory (Turing Machines, Decidability)
  |
  v
Classical Complexity (P, NP, NP-completeness, Polynomial Hierarchy)
  |
  v
Parameterized Complexity Basics (FPT, W-hierarchy, Kernelization)
  |
  v
Kernel Lower Bounds (THIS MODULE)
  |-- OR-Composition Framework (Bodlaender et al. 2009)
  |-- AND-Distillation (Fortnow-Santhanam 2011)
  |-- Cross-Composition (Hermelin-Wu 2012)
  |-- SETH Sparsification (Dell-van Melkebeek 2014)
  |
  v
Advanced Parameterized Complexity (Lossy kernels, Turing kernels)
```

## Internal Module Dependency Tree

```
parameterized_problem.h/.c          (L1-L3: foundational types)
  |
  +-- kernel_lower_bounds.h/.c      (L1-L6: main interface, queries)
  |     |
  |     +-- kernel_size_bound.h/.c  (L5-L8: size bounds, sparsification)
  |
  +-- or_composition.h/.c           (L3-L5: OR-composition)
  |
  +-- cross_composition.h/.c        (L3-L5: cross-composition, AND-compression)
```

## Knowledge Dependencies

### To understand this module, you need:

1. **P vs NP, NP-completeness** — The fundamental complexity classes
2. **Polynomial hierarchy** — PH, Σᵖₙ, Πᵖₙ
3. **NP ⊆ coNP/poly condition** — The key assumption for kernel lower bounds
4. **FPT** — Fixed-Parameter Tractability definition
5. **Kernelization** — Basic kernelization concept and examples
6. **W-hierarchy** — W[1], W[2], ..., W[P]

### This module provides foundations for:

1. **Lossy Kernelization** — Approximate kernels with error bounds
2. **Turing Kernelization** — Adaptive kernel queries
3. **Meta-Kernelization** — Automatic kernelization discovery
4. **Parameterized Approximation** — Approximation + kernelization
5. **Fine-Grained Complexity** — SETH-based tight bounds
6. **Proof Complexity** — Lower bound proof systems

## L9 Research Frontiers (from this module)

| Frontier | Connection |
|----------|-----------|
| Kernelization landscape | Complete classification of which FPT problems have poly kernels |
| Lossy kernelization | Relaxing correctness for smaller kernels |
| Turing kernelization | Many-one vs Turing kernelization power |
| Meta-kernelization | Can we automatically find kernels? |
| Param. approximation kernels | Combine approximation ratio with kernel size |
