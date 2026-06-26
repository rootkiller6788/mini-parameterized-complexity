# Mini Parameterized Complexity

A collection of **from-scratch, zero-dependency C implementations** of parameterized complexity theory. Each module maps to MIT, Stanford, and CMU graduate courses, translating fundamental results—FPT tractability, W-hierarchy, treewidth, kernelization, bidimensionality, Courcelle's theorem, and ETH-based lower bounds—into runnable C code.

## Sub-Modules

| Sub-Module | Topics | Key Courses |
|-----------|--------|-------------|
| [mini-bidimensionality-theory](mini-bidimensionality-theory/) | Bidimensionality meta-theorem, grid minor theorem, Baker's technique for EPTAS, subexponential FPT on planar graphs | MIT 6.890, Stanford CS254 |
| [mini-courcelle-theorem-mso](mini-courcelle-theorem-mso/) | Courcelle's theorem, MSO logic decidability in linear time, bounded treewidth graphs, MSO2 expressiveness | MIT 6.890, CMU 15-751 |
| [mini-exponential-time-hypothesis](mini-exponential-time-hypothesis/) | ETH/SETH conjectures, sparsification lemma, fine-grained complexity, parameterized consequences of ETH | MIT 6.890, Stanford CS254 |
| [mini-fpt-tractability](mini-fpt-tractability/) | FPT algorithm design: bounded search trees, kernelization, color-coding, iterative compression, treewidth DP | MIT 6.890, CMU 15-751 |
| [mini-kernelization-theory](mini-kernelization-theory/) | Kernelization algorithms, crown reduction, sunflower lemma, kernel size bounds, polynomial kernels | MIT 6.890, UT CS395T |
| [mini-lower-bounds-for-kernels](mini-lower-bounds-for-kernels/) | Kernelization lower bounds, AND/OR-composition, cross-composition, Dell–van Melkebeek tight bounds | MIT 6.890, Stanford CS254 |
| [mini-treewidth-pathwidth](mini-treewidth-pathwidth/) | Treewidth and pathwidth computation, DP on tree decompositions, Bodlaender's linear-time algorithm, Courcelle applications | MIT 6.890, CMU 15-751 |
| [mini-w-hierarchy-completeness](mini-w-hierarchy-completeness/) | W[1]/W[2]/W[t] hierarchy, parameterized completeness, FPT-reductions, circuit weft, W[1] ≠ FPT conjecture | MIT 6.890, UT CS395T |

## Design Philosophy

- **Zero external dependencies** — pure C (C99/C11), only `libc` and `libm`
- **Self-contained modules** — each directory has its own `Makefile`, `include/`, `src/`, `examples/`, `demos/`, `tests/`
- **Theory-to-code mapping** — every module includes `docs/` with course-alignment notes and knowledge coverage reports
- **Proof-as-code** — FPT algorithms, kernelization reductions, W-hierarchy completeness proofs, and treewidth DP are all executable and verifiable

## Building

Each module is standalone. Navigate to a module directory and run:

```bash
cd mini-bidimensionality-theory
make all    # build everything
make test   # run tests
```

Requires **GCC** and **GNU Make**.

## Project Structure

```
mini-parameterized-complexity/
├── mini-bidimensionality-theory/       # Grid minor theorem, Baker's technique, subexponential FPT on planar graphs
├── mini-courcelle-theorem-mso/         # Courcelle's theorem, MSO logic, linear-time decidability on bounded treewidth
├── mini-exponential-time-hypothesis/   # ETH & SETH, sparsification lemma, fine-grained complexity transfers
├── mini-fpt-tractability/              # Bounded search trees, color-coding, iterative compression, parameterized reductions
├── mini-kernelization-theory/          # Crown reduction, sunflower lemma, kernel size bounds, equivalence theorem
├── mini-lower-bounds-for-kernels/      # AND/OR composition, cross-composition, Dell–van Melkebeek tight lower bounds
├── mini-treewidth-pathwidth/           # Treewidth, pathwidth, DP on tree decompositions, Bodlaender's algorithm
└── mini-w-hierarchy-completeness/      # W[1]–W[t] hierarchy, parameterized completeness, circuit weft, FPT-reductions
```

## License

MIT
