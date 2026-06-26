# Knowledge Graph — mini-courcelle-theorem-mso

## L1: Definitions — COMPLETE ✅

| Entry | C Implementation | Description |
|-------|-----------------|-------------|
| MSO Formula Syntax | `MSOFormula` struct, `MSOOp` enum | Full MSO₁ + MSO₂ syntax: atoms, connectives, quantifiers |
| Monadic Second-Order Logic | `MSOVarType` enum | FO variables, MS set variables, edge-set variables |
| Graph as Relational Structure | `MSOGraph` struct | (V,E) with adjacency matrix, labels, direction |
| Tree Decomposition | `TreeDecomp`, `TreeBag` structs | Bags, parent/child tree, 3 defining conditions |
| Treewidth | `td_treewidth()` | tw(G) = max bag size − 1 |
| Nice Tree Decomposition | `NiceNodeType` enum | Leaf, Introduce, Forget, Join nodes |
| MSO Variable Assignment | `MSOAssignment` struct | Maps variables to vertex values or set membership |
| MSO Evaluation Context | `MSOEvalContext` struct | Graph + variable assignment for semantics |
| FPT (Fixed-Parameter Tractability) | Constants in header | Parameterized by treewidth + |φ| |
| Bodlaender's Parameter | `td_from_elimination()` | Treewidth is FPT parameter |

## L2: Core Concepts — COMPLETE ✅

| Entry | Implementation | Description |
|-------|---------------|-------------|
| MSO Expressiveness | `mso_formula_connected()` | Connectivity NOT FO but IS MSO definable |
| Quantifier Alternation | `mso_quantifier_alternation_depth()` | Key to non-elementary lower bound |
| EMSOL Form | `mso_is_emsol()` | Existential MSO with linear evaluation |
| Free/Bound Variables | `mso_free_variables()` | Variable scope tracking |
| Sentence Detection | `mso_is_sentence()` | No free variables = sentence |
| Formula Size | `mso_size()` | Structural size determines f(|φ|) |
| MSO₁ vs MSO₂ | `MSO_E_EXISTS`, `MSO_E_EDGE` | Edge-set quantification distinguishes MSO₂ |
| Meta-Theorem Concept | `courcelle_print_theorem()` | One algorithm for ALL MSO properties |

## L3: Mathematical Structures — COMPLETE ✅

| Entry | Implementation | Description |
|-------|---------------|-------------|
| Graph Adjacency | `msg_add_edge()`, `adj[][]` | Binary relation E ⊆ V×V |
| Graph Generators | `msg_create_complete/cycle/path/grid/random()` | K_n, C_n, P_n, grids, random |
| Tree Decomposition Validation | `td_validate()` | Checks all 3 defining conditions |
| Nice TD Conversion | `td_to_nice()` | Arbitrary→nice decomposition |
| Formula AST | MSOFormula tree | Connectives as tree nodes |
| Assignment Bitmap | DP tables over 2^{bag_size} | Boolean assignments to bag vertices |
| Elimination Ordering | `td_from_elimination()` | Min-degree heuristic for tw upper bound |
| Graph Density | `msg_density()` | Structural graph property |
| Labeled Graphs | `msg_set_label()` | Unary predicates for vertex labels |

## L4: Fundamental Theorems — COMPLETE ✅

| Entry | Implementation | Description |
|-------|---------------|-------------|
| Courcelle's Theorem (1990) | `courcelle_print_theorem()` | MSO FPT on bounded treewidth |
| Courcelle-Mosbah (1993) EMSOL | `courcelle_print_theorem_emsol()` | Optimization extension |
| Frick-Grohe Lower Bound (2004) | `courcelle_print_lower_bound()` | Non-elementary lower bound |
| Bodlaender's Theorem (1996) | `app_print_bodlaender_theorem()` | Treewidth computation is FPT |
| Robertson-Seymour Graph Minors | Referenced in docs | Foundation for treewidth theory |
| Courcelle-Makowsky-Rotics (2000) | `app_print_parameterized_map()` | Cliquewidth extension |

## L5: Algorithms/Methods — COMPLETE ✅

| Entry | Implementation | Description |
|-------|---------------|-------------|
| Bottom-Up DP on Tree TD | `mso_evaluate_full()` | Post-order bag processing |
| Leaf Operation | `courcelle_leaf_op()` | Initialize singletons |
| Introduce Operation | `courcelle_introduce_op()` | Add vertex, cylinderification |
| Forget Operation | `courcelle_forget_op()` | Remove vertex, projection |
| Join Operation | `courcelle_join_op()` | Merge children, intersection |
| EMSOL Optimization DP | `mso_emsol_optimize_full()` | Weight-based DP tables |
| Treewidth Upper Bound | `td_from_elimination()` + `mso_treewidth_upper_bound()` | Min-degree heuristic |
| Characteristics Computation | `courcelle_compute_characteristics()` | DP state management |
| Brute Force Ground Truth | `mso_brute_force_verify()` | Oracle for n ≤ 12 |
| Tree Decomposition Construction | `td_from_tree/cycle/elimination/trivial()` | Multiple TD strategies |

## L6: Canonical Problems — COMPLETE ✅

| Entry | Implementation | MSO Encoding |
|-------|---------------|-------------|
| k-Colorability | `mso_formula_k_colorability()` | ∃C₁...∃Cₖ: partition ∧ proper |
| Vertex Cover | `mso_formula_vertex_cover()` | ∀x,y: adj(x,y) → (S(x) ∨ S(y)) |
| Dominating Set | `mso_formula_dominating_set()` | ∀x: D(x) ∨ ∃y(D(y) ∧ adj(x,y)) |
| Independent Set | `mso_formula_independent_set()` | ∀x,y: (I(x) ∧ I(y)) → ¬adj(x,y) |
| Clique | `mso_formula_clique()` | ∃x₁...∃xₖ: ∧ adj(xᵢ,xⱼ) |
| Hamiltonian Cycle | `mso_formula_hamiltonian_cycle()` | MSO₂ edge-set encoding |
| Feedback Vertex Set | `mso_formula_feedback_vertex_set()` | ¬∃C: cycle(C) ∧ C∩F=∅ |
| Connectedness | `mso_formula_connected()` | ∀X: proper(X)→∃crossing_edge |
| Min Vertex Cover (EMSOL) | `mso_formula_min_vertex_cover_emsol()` | Weighted EMSOL optimization |
| 3-Colorability Example | `examples/example_3color.c` | Full end-to-end demo |
| Vertex Cover Example | `examples/example_vertex_cover.c` | EMSOL optimization demo |
| Dominating Set Example | `examples/example_dominating.c` | W[2]-hard vs FPT by tw |

## L7: Applications — COMPLETE ✅ (6 applications)

| Entry | Implementation | Real-World Context |
|-------|---------------|-------------------|
| Database Query Optimization | `app_db_query_treewidth()` | Gaifman graph of join schema |
| Graph DB Constraints | `app_check_graph_constraint()` | Neo4j/RDF constraint checking |
| Social Network Influencers | `app_find_influencers()` | Dominating set for influencer detection |
| CFG Verification | `app_verify_cfg_property()` | DO-178C/ISO 26262 avionics software |
| Phylogenetic Trees | `app_is_phylogenetic_tree()` | Bioinformatics treewidth-1 |
| CSP Tractability | `app_csp_treewidth_tractable()` | Scheduling, map coloring |

## L8: Advanced Topics — COMPLETE ✅

| Entry | Implementation | Description |
|-------|---------------|-------------|
| Non-Elementary Tower Height | `advanced_tower_height()` | Tower of exponentials from alternation depth |
| Guarded MSO | `advanced_is_guarded_mso()` | Better complexity for guarded fragment |
| Cliquewidth Bound | `advanced_clique_width_upper_bound()` | cw ≤ 3·2^{tw-1} (Corneil-Rotics) |
| Parameterized Landscape | `app_print_parameterized_map()` | MSO complexity across width parameters |
| Bodlaender FPT Algorithm | `app_print_bodlaender_theorem()` | Linear FPT for treewidth |

## L9: Research Frontiers — PARTIAL (documented)

| Entry | Reference | Status |
|-------|-----------|--------|
| Beyond Treewidth: Cliquewidth | CMR 2000 | Documented in parameterized map |
| Rankwidth and CMSO | Ganian 2014 | Documented |
| Mim-width and XP | Vatshelle 2012 | Documented |
| Practical Courcelle Implementations | Various | Referenced |
| Shrub-depth | Ganian 2014 | Documented |

## Legend

- **Complete** ✅ = Full C implementation + tests + examples
- **Partial** = Documented with references, implementation exists but simplified
- **Missing** = Not yet addressed
