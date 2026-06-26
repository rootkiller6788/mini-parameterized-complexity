# Knowledge Graph — Kernel Lower Bounds

## L1: Definitions

| Entry | C Type/Function | File |
|-------|----------------|------|
| KernelBound | `typedef struct { ... } KernelBound` | `include/kernel_lower_bounds.h` |
| CompositionProof | `typedef struct { ... } CompositionProof` | `include/kernel_lower_bounds.h` |
| InstanceGroup | `typedef struct { ... } InstanceGroup` | `include/kernel_lower_bounds.h` |
| ParameterizedProblem | `typedef struct { ... } ParameterizedProblem` | `include/parameterized_problem.h` |
| KernelResult | `typedef struct { ... } KernelResult` | `include/parameterized_problem.h` |
| FPTReduction | `typedef struct { ... } FPTReduction` | `include/parameterized_problem.h` |
| Distillation | `typedef struct { ... } Distillation` | `include/parameterized_problem.h` |
| ORComposition | `typedef struct { ... } ORComposition` | `include/or_composition.h` |
| CrossComposition | `typedef struct { ... } CrossComposition` | `include/cross_composition.h` |
| KernelSizeRecord | `typedef struct { ... } KernelSizeRecord` | `include/kernel_size_bound.h` |
| ParameterFunc | `typedef int (*ParameterFunc)(...)` | `include/parameterized_problem.h` |
| CompositionKind | `enum { COMPOSE_OR, COMPOSE_AND, ... }` | `include/kernel_lower_bounds.h` |

## L2: Core Concepts

| Concept | Implementation | File |
|---------|---------------|------|
| FPT ⇔ Kernel equivalence | `fpt_implies_kernel_existence()` | `src/parameterized_problem.c` |
| W[1]-hardness vs kernels | `w1_hard_prevents_poly_kernel()` | `src/parameterized_problem.c` |
| Kernel-preserving FPT-reduction | `fptr_is_poly_kernel_preserving()` | `src/parameterized_problem.c` |
| Polynomial distillation condition | `dist_is_polynomial()` | `src/parameterized_problem.c` |
| Brute-force FPT bound | `fpt_brute_force_bound()` | `src/parameterized_problem.c` |
| Composition paradigm | `ORComposition` + `CrossComposition` | `src/or_composition.c`, `src/cross_composition.c` |

## L3: Mathematical Structures

| Structure | Type/Function | File |
|-----------|--------------|------|
| OR-composition formal def | `ORComposition` struct | `include/or_composition.h` |
| Cross-composition formal def | `CrossComposition` struct | `include/cross_composition.h` |
| Composition graph/proof tree | `CompositionProof` struct | `include/kernel_lower_bounds.h` |
| Instance encoding sets | `InstanceGroup`, `ORInstanceSet` | `include/kernel_lower_bounds.h`, `include/or_composition.h` |
| Unparameterized instance | `UnparamInstance`, `UnparamInstanceSet` | `include/cross_composition.h` |
| Parameterization functions | `par_by_k`, `par_by_log_n`, `par_by_treewidth` | `src/parameterized_problem.c` |

## L4: Fundamental Laws

| Theorem | Implementation | File |
|---------|---------------|------|
| Bodlaender et al. (2009) OR-Distillation | `orc_implies_no_poly_kernel()`, `orc_print_theorem()` | `src/or_composition.c` |
| Fortnow-Santhanam (2011) AND-Distillation | `cc_fortnow_santhanam_violation()`, `cc_print_fortnow_santhanam_theorem()` | `src/cross_composition.c` |
| Hermelin-Wu (2012) Cross-Composition | `cc_implies_no_poly_kernel()`, `cc_print_hermelin_wu_theorem()` | `src/cross_composition.c` |
| Dell-van Melkebeek (2014) Sparsification | `ksb_dcnf_sat_sparsification_bound()`, `ksb_violates_seth_barrier()` | `src/kernel_size_bound.c` |
| Bodlaender-Yap Condition | `orc_bodlaender_yap_condition()` | `src/or_composition.c` |

## L5: Algorithms/Methods

| Method | Implementation | File |
|--------|---------------|------|
| OR-composition: disjoint union | `orc_clique_disjoint_union()` | `src/or_composition.c` |
| OR-composition: PATH | `orc_path_or_composition()` | `src/or_composition.c` |
| OR-composition: Set Cover | `orc_setcover_union()` | `src/or_composition.c` |
| Cross-comp: SAT→DS | `cc_sat_to_dominating_set()` | `src/cross_composition.c` |
| Cross-comp: HS→DS | `cc_hittingset_to_dominatingset()` | `src/cross_composition.c` |
| Cross-comp: 3COL→Pathwidth | `cc_3coloring_to_pathwidth()` | `src/cross_composition.c` |
| Cross-comp: CLIQUE→kCLIQUE | `cc_clique_to_kclique()` | `src/cross_composition.c` |
| Vertex Cover 2k kernel | `ksb_vertex_cover_size()` | `src/kernel_size_bound.c` |
| FVS O(k²) kernel | `ksb_feedback_vertex_set_size()` | `src/kernel_size_bound.c` |
| k-Cycle O(k² log k) | `ksb_cycle_size()` | `src/kernel_size_bound.c` |
| Composition validation | `orc_validate_construction()` | `src/or_composition.c` |
| Parameter bound verification | `orc_check_param_bound()`, `cc_check_param_bound()` | `src/or_composition.c`, `src/cross_composition.c` |

## L6: Canonical Problems

| Problem | Poly Kernel? | Evidence Function | File |
|---------|-------------|-------------------|------|
| k-CLIQUE | NO | `kb_no_polynomial_kernel()` | `src/kernel_lower_bounds.c` |
| k-DOMINATING SET | NO | `kb_no_polynomial_kernel()` | `src/kernel_lower_bounds.c` |
| k-PATH / LONGEST PATH | NO | `kb_no_polynomial_kernel()` | `src/kernel_lower_bounds.c` |
| k-SET COVER | NO | `kb_no_polynomial_kernel()` | `src/kernel_lower_bounds.c` |
| k-STEINER TREE | NO | `kb_no_polynomial_kernel()` | `src/kernel_lower_bounds.c` |
| VERTEX COVER | YES (2k) | `ksb_vertex_cover_size()` | `src/kernel_size_bound.c` |
| FEEDBACK VERTEX SET | YES (O(k²)) | `ksb_feedback_vertex_set_size()` | `src/kernel_size_bound.c` |
| k-CYCLE | YES (O(k² log k)) | `ksb_cycle_size()` | `src/kernel_size_bound.c` |

## L7: Applications

| Application | Implementation | File |
|-------------|---------------|------|
| Structural bioinformatics (motif finding via k-CLIQUE) | Referenced | `examples/example_clique_lower_bound.c` |
| Bounded model checking (k-PATH lower bound) | Referenced | `examples/example_fortnow_santhanam.c` |
| Graph compression (positive kernel cases) | `ksb_*` functions | `src/kernel_size_bound.c` |
| Preprocessing in SAT solvers (SETH sparsification) | `ksb_violates_seth_barrier()` | `src/kernel_size_bound.c` |

## L8: Advanced Topics

| Topic | Implementation | File |
|-------|---------------|------|
| SETH-based tight lower bounds | `ksb_dcnf_sat_sparsification_bound()` | `src/kernel_size_bound.c` |
| Dell-van Melkebeek framework | `ksb_violates_seth_barrier()` | `src/kernel_size_bound.c` |
| k-PATH tight bound (no O(k^{2-ε}) kernel) | `ksb_kpath_seth_lower_bound()` | `src/kernel_size_bound.c` |
| AND vs OR compression barriers | `ksb_and_compression_possible()`, `ksb_or_compression_possible()` | `src/kernel_size_bound.c` |
| Fortnow-Santhanam AND-distillation | `cc_fortnow_santhanam_violation()` | `src/cross_composition.c` |

## L9: Research Frontiers

| Topic | Status | Notes |
|-------|--------|-------|
| Kernelization landscape classification | Documented | Which problems have/do not have poly kernels? |
| Meta-kernelization | Documented | Automatic kernelization from problem descriptions |
| Lossy kernelization | Documented | Approximate kernels with bounded error |
| Turing kernelization | Documented | Beyond standard many-one kernelization |
| Parameterized approximation + kernels | Documented | Combining approximation and kernelization |
