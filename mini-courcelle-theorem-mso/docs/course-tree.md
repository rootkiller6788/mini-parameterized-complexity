# Course Tree — mini-courcelle-theorem-mso

## Prerequisites

```
First-Order Logic (FO)
  └─ Monadic Second-Order Logic (MSO) ← THIS MODULE
       ├─ MSO Syntax (L1)
       ├─ MSO Semantics on Graphs (L1)
       ├─ Tree Decompositions (L1)
       │    └─ Treewidth (L1)
       ├─ Nice Tree Decompositions (L3)
       └─ Courcelle's Theorem (L4)
            ├─ Decision Version (L4)
            ├─ EMSOL Optimization (L4)
            ├─ Frick-Grohe Lower Bound (L4)
            ├─ Bodlaender's Theorem (L4)
            ├─ DP on Decompositions (L5)
            │    ├─ Leaf / Introduce / Forget / Join (L5)
            │    ├─ EMSOL DP (L5)
            │    └─ Characteristics (L5)
            ├─ Canonical Problems (L6)
            │    ├─ 3-Colorability
            │    ├─ Vertex Cover
            │    ├─ Dominating Set
            │    ├─ Independent Set
            │    ├─ Clique
            │    ├─ Hamiltonian Cycle
            │    ├─ Feedback Vertex Set
            │    └─ Connectedness
            ├─ Applications (L7)
            │    ├─ Database Query Optimization
            │    ├─ Graph DB Constraints
            │    ├─ Social Network Influencers
            │    ├─ CFG Verification
            │    ├─ Phylogenetic Trees
            │    └─ CSP Tractability
            └─ Advanced Topics (L8)
                 ├─ Non-Elementary Lower Bounds
                 ├─ Guarded MSO
                 ├─ Cliquewidth Upper Bound
                 └─ Parameterized Landscape

Related Modules in mini-theory-of-computation:
  mini-cook-levin-theorem/     ← NP-completeness framework
  mini-p-np-np-completeness/   ← Complexity classes
  mini-circuit-complexity/     ← Circuit lower bounds
  mini-fine-grained-complexity/ ← Tight bounds
  mini-parameterized-complexity/ ← FPT, W-hierarchy

Future Extensions:
  mini-parameterized-complexity/mini-cliquewidth/
  mini-parameterized-complexity/mini-treewidth-algorithms/
```

## Dependency Graph (Knowledge Levels)

```
L1 ──→ L2 ──→ L3
 │       │      │
 │       │      └──→ L5 (Algorithms need structures)
 │       └──────────→ L4 (Concepts feed theorems)
 └──────────────────→ L6 (Definitions feed problems)
                       │
                       └──→ L7 (Problems feed applications)
                            │
                            └──→ L8 (Applications feed advanced topics)
                                 │
                                 └──→ L9 (Research frontiers)
```

## L9: Research Frontiers

- Beyond treewidth: cliquewidth (CMR 2000), rankwidth (Ganian 2014), mim-width (Vatshelle 2012)
- Practical Courcelle: automating formula→automaton→evaluation pipeline
- Lower bounds: tight non-elementary hierarchy for MSO on words/trees
- Combining parameters: treewidth + solution size (multi-parameter FPT)
- MSO on infinite structures (Caucal hierarchy)
