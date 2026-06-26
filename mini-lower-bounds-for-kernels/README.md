# mini-lower-bounds-for-kernels

> Kernel Lower Bounds in Parameterized Complexity Theory

---

## Module Status: COMPLETE ✅

- **L1-L6**: Complete
- **L7**: Partial+ (4 applications documented)
- **L8**: Complete (5 advanced topics implemented)
- **L9**: Partial (research frontiers documented)

**Line count**: 3053 lines (include/ + src/) ✅

---

## Quick Start

```bash
make        # Build library + tests + examples
make test   # Run all tests
./tests/run_tests
```

---

## 九层知识覆盖摘要 (Nine-Level Knowledge Coverage)

| Level | Name | Status | Key Deliverables |
|-------|------|--------|------------------|
| **L1** | Definitions | ✅ Complete | 12+ structs: KernelBound, ParameterizedProblem, ORComposition, CrossComposition, etc. |
| **L2** | Core Concepts | ✅ Complete | FPT ⇔ Kernel equivalence, W-hierarchy, distillation, parameterization functions |
| **L3** | Math Structures | ✅ Complete | OR-composition, Cross-composition, InstanceGroup, FPTReduction |
| **L4** | Fundamental Laws | ✅ Complete | Bodlaender OR-distillation, Fortnow-Santhanam AND-distillation, Hermelin-Wu cross-comp, Dell-van Melkebeek sparsification |
| **L5** | Algorithms | ✅ Complete | 4 OR-constructions, 4 cross-constructions, 5 positive kernel computations |
| **L6** | Canonical Problems | ✅ Complete | k-CLIQUE, k-DS, k-PATH, k-STEINER (no poly kernel); VC, FVS, k-CYCLE (poly kernel) |
| **L7** | Applications | ✅ Partial+ | Bioinformatics, model checking, SAT preprocessing, graph compression |
| **L8** | Advanced Topics | ✅ Complete | SETH tight bounds, sparsification, AND/OR compression barriers |
| **L9** | Research Frontiers | ✅ Partial | Kernelization landscape, lossy kernels, Turing kernels (documented) |

---

## Core Definitions (L1)

| Definition | Type | Header |
|-----------|------|--------|
| Kernel Bound | `KernelBound` | `kernel_lower_bounds.h` |
| Composition Proof | `CompositionProof` | `kernel_lower_bounds.h` |
| Parameterized Problem | `ParameterizedProblem` | `parameterized_problem.h` |
| Kernel Result | `KernelResult` | `parameterized_problem.h` |
| FPT Reduction | `FPTReduction` | `parameterized_problem.h` |
| Distillation | `Distillation` | `parameterized_problem.h` |
| OR Composition | `ORComposition` | `or_composition.h` |
| Cross Composition | `CrossComposition` | `cross_composition.h` |
| Kernel Size Record | `KernelSizeRecord` | `kernel_size_bound.h` |

---

## Core Theorems (L4)

### 1. Bodlaender et al. (2009) — OR-Distillation Barrier
> If an NP-hard parameterized problem admits an OR-distillation algorithm, then **NP ⊆ coNP/poly**.

```
orc_implies_no_poly_kernel(c)  →  true if lower bound applies
```

### 2. Fortnow-Santhanam (2011) — AND-Distillation Barrier
> If an NP-complete problem admits AND-distillation (compressing t instances to size poly(n, log t)), then **NP ⊆ coNP/poly**.

```
cc_fortnow_santhanam_violation(t, n, compressed, is_NPC) → true if barrier violated
```

### 3. Hermelin-Wu (2012) — Cross-Composition Theorem
> If NP-hard problem A cross-composes to parameterized problem B, then B has **no polynomial kernel** (unless NP ⊆ coNP/poly).

```
cc_implies_no_poly_kernel(cc)  →  true if lower bound applies
```

### 4. Dell-van Melkebeek (2014) — SETH Sparsification
> For d ≥ 3, d-CNF-SAT has **no sparsification to O(n^{d-ε}) clauses** under SETH.

```
ksb_violates_seth_barrier(n, compressed_n, d) → true if SETH barrier violated
```

### 5. FPT ⇔ Kernel Equivalence (Downey-Fellows 1999)
> A parameterized problem is FPT **iff** it admits a kernelization (of some computable size).

```
fpt_implies_kernel_existence(p)  →  returns p->is_FPT
```

---

## Core Algorithms (L5)

| Algorithm | Function | File |
|-----------|---------|------|
| Disjoint Union OR-comp (k-CLIQUE) | `orc_clique_disjoint_union()` | `or_composition.c` |
| Disjoint Union OR-comp (k-PATH) | `orc_path_or_composition()` | `or_composition.c` |
| Universe Union OR-comp (Set Cover) | `orc_setcover_union()` | `or_composition.c` |
| Cross-comp: 3SAT → DS | `cc_sat_to_dominating_set()` | `cross_composition.c` |
| Cross-comp: CLIQUE → k-CLIQUE | `cc_clique_to_kclique()` | `cross_composition.c` |
| Cross-comp: HS → DS | `cc_hittingset_to_dominatingset()` | `cross_composition.c` |
| Cross-comp: 3COL → Pathwidth | `cc_3coloring_to_pathwidth()` | `cross_composition.c` |
| Vertex Cover 2k Kernel | `kb_vertex_cover_kernel_size()` | `kernel_lower_bounds.c` |
| FVS O(k²) Kernel | `kb_fvs_kernel_size_upper()` | `kernel_lower_bounds.c` |
| k-Cycle O(k² log k) Kernel | `kb_cycle_kernel_size_upper()` | `kernel_lower_bounds.c` |
| Composition Validation | `orc_validate_construction()` | `or_composition.c` |

---

## Canonical Problems (L6)

### No Polynomial Kernel (conditional on NP ⊈ coNP/poly)
| Problem | Technique | Reference |
|---------|----------|-----------|
| **k-CLIQUE** | OR-composition (disjoint union) | Bodlaender et al. 2009 |
| **k-DOMINATING SET** | Cross-composition from Hitting Set | Dom et al. 2009 |
| **k-PATH** | OR-composition + SETH tight bound | Bodlaender 2009, Dell-van Melkebeek 2014 |
| **k-SET COVER** | Cross-composition | Dom et al. 2009 |
| **k-STEINER TREE** | Cross-composition | Dom et al. 2009 |
| **k-INDEPENDENT SET** | Complement of k-CLIQUE | Bodlaender et al. 2009 |

### Polynomial Kernel EXISTS
| Problem | Kernel Size | Reference |
|---------|------------|-----------|
| **VERTEX COVER** | 2k | Nemhauser-Trotter 1975 |
| **FEEDBACK VERTEX SET** | O(k²) | Thomassé 2010 |
| **k-CYCLE** | O(k² log k) | Color-coding |
| **CLUSTER EDITING** | O(k²) | Guo 2009 |
| **MAX LEAF SPANNING TREE** | 3.75k | Fellows et al. 2005 |
| **d-HITTING SET** | O(k^{d-1}) | Abu-Khzam 2010 |

---

## 九校课程映射 (Nine-School Curriculum Mapping)

| School | Course | Relevant Topics |
|--------|--------|----------------|
| **MIT** | 6.841 Adv Complexity | Parameterized complexity, FPT, kernelization |
| **Stanford** | CS254 Computational Complexity | Lower bounds, instance compression |
| **Berkeley** | CS278 Computational Complexity | PCP connections, Fortnow-Santhanam |
| **CMU** | 15-855 Graduate Complexity | Parameterized algorithms, composition |
| **Princeton** | COS 522 Computational Complexity | Kernelization lower bounds |
| **Caltech** | CS 151 Complexity Theory | Barriers, conditional lower bounds |
| **Cambridge** | Part II/III Complexity Theory | Kernelization framework |
| **Oxford** | Advanced Complexity Theory | Lower bound proofs |
| **ETH** | 263-4650 Advanced Complexity | Composition proofs, distillations |

---

## Conditional Implication Hierarchy

```
P ≠ NP
  → NP ⊈ P/poly
    → NP ⊈ coNP/poly  ← MOST kernel lower bounds live here
      → PH infinite
        → ETH (Exponential Time Hypothesis)
          → SETH (Strong ETH) ← Tight bounds (Dell-van Melkebeek 2014)
```

---

## File Structure

```
mini-lower-bounds-for-kernels/
├── README.md                          ← This file
├── Makefile
├── include/
│   ├── kernel_lower_bounds.h          ← Main types + API (140 lines)
│   ├── parameterized_problem.h        ← Parameterized problem theory (127 lines)
│   ├── or_composition.h               ← OR-composition framework (147 lines)
│   ├── cross_composition.h            ← Cross-composition framework (138 lines)
│   └── kernel_size_bound.h            ← Size bounds + sparsification (160 lines)
├── src/
│   ├── kernel_lower_bounds.c          ← Main implementation (720 lines)
│   ├── parameterized_problem.c        ← Problem operations (277 lines)
│   ├── or_composition.c               ← OR-composition constructions (386 lines)
│   ├── cross_composition.c            ← Cross-composition + AND-distillation (382 lines)
│   └── kernel_size_bound.c            ← Size bounds + SETH bounds (576 lines)
├── tests/
│   └── test_kernel_lower_bounds.c     ← Full test suite (33 tests)
├── examples/
│   ├── example_clique_lower_bound.c   ← k-CLIQUE lower bound walkthrough
│   ├── example_composition_framework.c← Full composition framework demo
│   ├── example_fortnow_santhanam.c    ← AND-distillation + SETH bounds
│   └── example_kernel_positive_cases.c← Problems WITH poly kernels
├── demos/
│   └── demo_kernel_bounds.c           ← Complete knowledge demo
├── benches/
│   └── bench_composition.c            ← Micro-benchmarks
└── docs/
    ├── knowledge-graph.md             ← L1-L9 knowledge map
    ├── coverage-report.md             ← Coverage assessment (16/18 COMPLETE)
    ├── gap-report.md                  ← Gap analysis (no critical gaps)
    ├── course-alignment.md            ← Nine-school curriculum mapping
    └── course-tree.md                 ← Prerequisite dependencies
```

---

## Key Insight

**Kernel lower bounds reveal a fundamental tension in parameterized complexity:**
preprocessing can reduce instance size, but NOT arbitrarily. The composition
framework (Bodlaender, Fortnow-Santhanam, Hermelin-Wu, Dell-van Melkebeek)
gives a systematic method to prove when polynomial-sized kernels are impossible,
connecting parameterized complexity to classical complexity theory via the
**NP ⊆ coNP/poly** barrier.

The kernelization frontier — the exact boundary between problems that do and
do not have polynomial kernels — is an active research area and a central
question in parameterized complexity.

---

## References

1. **Bodlaender, Downey, Fellows, Hermelin** (2009). On problems without polynomial kernels. *J. Comput. Syst. Sci.* 75(8):423-434.
2. **Fortnow & Santhanam** (2011). Infeasibility of instance compression and succinct PCPs for NP. *J. Comput. Syst. Sci.* 77(1):91-106.
3. **Hermelin & Wu** (2012). Weak compositions and their applications to polynomial lower bounds for kernelization. *J. Comput. Syst. Sci.*
4. **Dell & van Melkebeek** (2014). Satisfiability allows no nontrivial sparsification unless the polynomial-time hierarchy collapses. *J. ACM* 61(4):23:1-23:27.
5. **Downey & Fellows** (1999). *Parameterized Complexity*. Springer.
6. **Cygan, Fomin, Kowalik, Lokshtanov, Marx, Pilipczuk, Pilipczuk, Saurabh** (2015). *Parameterized Algorithms*. Springer.
