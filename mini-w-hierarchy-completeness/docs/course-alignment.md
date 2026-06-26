# Course Alignment — mini-w-hierarchy-completeness

## MIT — 6.841 Advanced Complexity Theory
| Topic | Implementation |
|-------|---------------|
| W-hierarchy definition via circuits | `WCircuit`, `wc_get_weft()` |
| Parameterized reductions | `FPTReduction`, `fptr_compose()` |
| Structural complexity of W[t] | `w_verify_containment_chain()` |

## Stanford — CS254 Computational Complexity
| Topic | Implementation |
|-------|---------------|
| FPT algorithms | `kvc_decision_bst()`, `kpath_color_coding()` |
| Kernelization theory | `kvc_buss_kernelization()`, `pk_has_or_composition()` |
| ETH lower bounds | `eth_implies_W1_not_FPT()` |

## Berkeley — CS278 Computational Complexity
| Topic | Implementation |
|-------|---------------|
| PCP theorem connections | `eth_runtime_lower_bound()` |
| Hardness of approximation | `apx_analyze()`, `ksc_greedy_approx()` |
| Parameterized lower bounds | `seth_lower_bound_clique()` |

## CMU — 15-855 Graduate Complexity
| Topic | Implementation |
|-------|---------------|
| Algorithmic FPT toolkit | BST, kernelization, color-coding |
| Treewidth-based algorithms | `courcelle_evaluate()` |
| Implementation focus | All algorithms fully coded |

## Princeton — COS 522 Computational Complexity
| Topic | Implementation |
|-------|---------------|
| Parameterized approximation | `apx_greedy_setcover()`, `apx_greedy_vertexcover()` |
| Cryptographic connections | implicit in problem hardness |
| Interactive proofs for W[t] | not implemented |

## Caltech — CS 151 Complexity Theory
| Topic | Implementation |
|-------|---------------|
| Circuit complexity connections | `WCircuit` weft analysis |
| Lower bound techniques | ETH/SETH bounds |

## Cambridge — Part III Advanced Complexity
| Topic | Implementation |
|-------|---------------|
| W-hierarchy proper proof | `w_hierarchy_is_proper()` |
| Completeness proofs | `kclique_is_W1_complete()`, etc. |
| Downey-Fellows framework | Full implementation |

## Oxford — Advanced Complexity Theory
| Topic | Implementation |
|-------|---------------|
| Courcelle's theorem | `courcelle_evaluate()`, MSO logic |
| Tree decompositions | `td_create_path()`, `td_make_nice()` |
| Quantum complexity connections | not implemented |

## ETH — 263-4650 Advanced Complexity
| Topic | Implementation |
|-------|---------------|
| Descriptive complexity | `mso_evaluate_bruteforce()` |
| Logic and computation | MSO formula construction |
| Formal verification connections | `is_courcelle_applicable()` |
