# Course Tree — mini-fpt-tractability

## Prerequisite Knowledge

```
NP-Completeness (Cook-Levin, Karp reductions)
  |
  v
Classical Complexity Classes (P, NP, coNP, PSPACE)
  |
  v
Parameterized Complexity Theory (this module)
  |
  +--> FPT Tractability
  |      |
  |      +--> Bounded Search Trees
  |      +--> Kernelization
  |      +--> Color-Coding
  |      +--> Iterative Compression
  |      +--> Treewidth DP
  |
  +--> W-Hierarchy
  |      |
  |      +--> W[1]-completeness (k-Clique)
  |      +--> W[2]-completeness (k-Dominating Set)
  |      +--> W[P]-completeness
  |
  +--> Structural Parameterization
  |      |
  |      +--> Treewidth / Pathwidth
  |      +--> Vertex Cover Number
  |      +--> FVS Number
  |      +--> Clique-width / Rank-width
  |
  +--> Lower Bounds
         |
         +--> ETH (Exponential Time Hypothesis)
         +--> Kernel Lower Bounds (composition)
         +--> SETH (Strong ETH)
```

## Dependencies Within This Module

```
fpt_core.h ───────── fpt_core.c (definitions, instances)
    |
    +─── fpt_tractability.h ─── fpt_tractability.c (algorithms, solvers)
    |         |
    |         +─── fpt_graph.c (graph representation)
    |         +─── fpt_reduction.h ─── fpt_reduction.c
    |         +─── fpt_algorithm.h ─── fpt_algorithm.c
    |         +─── fpt_parameterization.h ─── fpt_parameterization.c
    |         +─── fpt_advanced.h ─── fpt_advanced.c
    |
    +─── tests/test_fpt.c (unit tests L1-L6)
    +─── tests/test_fpt_extended.c (L8 tests)
    +─── examples/ (3+ end-to-end demos)
```

## Key Theorems and Their Code Location

| Theorem | File | Function |
|---------|------|----------|
| FPT definition: f(k)*poly(n) | fpt_tractability.c | fpt_fk_2k, fpt_poly_n2 |
| VC BST: O(2^k * n) | fpt_tractability.c | vc_bounded_search_tree |
| Buss kernel: O(k^2) | fpt_tractability.c | vc_buss_kernel |
| Nemhauser-Trotter: 2k kernel | fpt_tractability.c | vc_nemhauser_trotter_kernel |
| Crown reduction | fpt_tractability.c | vc_find_crown |
| W[1]-hardness of k-Clique | fpt_tractability.c | kclique_bruteforce |
| W[2]-hardness of DS | fpt_tractability.c | ds_branch |
| FVS FPT algorithm | fpt_tractability.c | fvs_bounded_search |
| Color-Coding | fpt_algorithm.c | cc_find_kpath |
| Iterative Compression | fpt_algorithm.c | ic_compress_vertex_cover |
| Treewidth DP | fpt_advanced.c | twdp_solve_vertex_cover |
| ETH bounds | fpt_advanced.c | eth_bound_create |
| Kernel lower bounds | fpt_advanced.c | fpt_print_kernel_lower_bounds |
