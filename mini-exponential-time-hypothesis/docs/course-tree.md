# Course Tree — mini-exponential-time-hypothesis

## Prerequisites (Dependencies)

```
P ≠ NP (Conjecture)
  └── ETH (Impagliazzo-Paturi 1999)
        ├── SETH (Calabro-Impagliazzo-Paturi 2009)
        │     ├── Fine-Grained Complexity
        │     │     ├── OV Conjecture
        │     │     ├── 3SUM Conjecture
        │     │     └── APSP Conjecture
        │     └── NSETH (Carmosino et al. 2016)
        ├── Parameterized ETH
        │     ├── FPT ≠ W[1]
        │     ├── W-Hierarchy (W[1], W[2], ..., W[P])
        │     └── Kernelization Lower Bounds
        ├── Gap-ETH (Manurangsi-Raghavendra 2016)
        │     └── FPT-Inapproximability
        ├── #ETH (Dell et al. 2014)
        │     └── Counting Complexity
        └── rETH (Randomized ETH)
              └── Derandomization Hardness
```

## What This Module Provides To

| Downstream Module | How ETH Module Supports It |
|------------------|---------------------------|
| Parameterized Complexity (mini-fpt-tractability) | ETH→FPT≠W[1], lower bounds for FPT algorithms |
| Kernelization Theory (mini-kernelization-theory) | ETH-based kernel size lower bounds |
| Lower Bounds for Kernels | ETH as foundation for no-polynomial-kernel proofs |
| W-Hierarchy Completeness | ETH as separator of W[t] levels |
| Treewidth/Pathwidth | ETH-based lower bounds for bounded-treewidth algorithms |
| Courcelle's Theorem (MSO) | ETH context for meta-theorem optimality |
| Bidimensionality Theory | ETH lower bounds for bidimensional problems |

## Internal Dependency Graph

```
eth.h (core types)
  ├── eth_params.h (parameterized types + Graph)
  │     └── eth_reductions.h (reductions + OV + HittingSet)
  ├── eth_approx.h (Gap-ETH + exact algorithms)
  └── eth_history.h (timeline + taxonomy)

src/eth.c (includes eth.h)
  ├── CNF/Assignment/SAT solvers (L1, L3, L5)
  ├── ETH/SETH lower bounds (L4)
  └── Subexponential classification (L2)

src/eth_params.c (includes eth.h + eth_params.h)
  ├── Graph operations (L3)
  ├── FPT algorithms (L5)
  └── W-hierarchy classification (L2, L4)

src/eth_reductions.c (includes eth.h + eth_params.h + eth_reductions.h)
  ├── Fine-grained reductions (L5)
  ├── OV/HittingSet problems (L6)
  └── SETH-hardness table (L7)

src/eth_approx.c (includes eth.h + eth_approx.h)
  ├── Gap-ETH (L8)
  ├── Exact algorithm records (L5, L8)
  └── Inapproximability (L7, L8)

src/eth_history.c (includes eth.h + eth_history.h)
  ├── Historical timeline (L1, L8)
  ├── ETH taxonomy (L8, L9)
  └── Variant consistency (L9)
```

## Knowledge Level Progression

```
L1 (Definitions) → L2 (Concepts) → L3 (Structures)
                                       ↓
                                  L4 (Laws/Theorems)
                                       ↓
                                  L5 (Algorithms)
                                       ↓
                                  L6 (Canonical Problems)
                                       ↓
                            L7 (Applications) → L8 (Advanced) → L9 (Frontiers)
```
