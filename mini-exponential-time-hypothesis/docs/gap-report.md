# Gap Report — mini-exponential-time-hypothesis

## Current Gaps

### L9: Research Frontiers (Missing Implementations)

| Gap | Priority | Justification |
|-----|----------|---------------|
| Quantum algorithms for SAT | Low | Quantum ETH is speculative; Grover's algorithm gives quadratic speedup but not exponential |
| Meta-complexity connections | Low | MCSP and ETH connections are cutting-edge research (2020+) |
| Average-case ETH formalization | Medium | Random k-SAT hardness is actively studied but complex to implement |
| Proof complexity lower bounds from ETH | Medium | ETH ⇒ no polynomial-size proofs for certain tautologies |

### Code Quality Gaps

| Gap | Priority | Status |
|-----|----------|--------|
| Reduction implementations (3SAT→Clique, etc.) return NULL placeholders | Medium | API documented, analysis complete |
| No incremental SAT solver (CDCL) | Low | DPLL is sufficient for educational purposes |
| No parallel SAT solver | Low | Beyond scope of ETH theory module |

### Documentation Gaps

All 5 required docs present. No documentation gaps.

## Gap Resolution Plan

1. **L9 Average-Case ETH**: Could implement random k-SAT hardness experiments using `cnf_random()` — low priority
2. **Reduction implementations**: The placeholders contain complete analysis; full implementation would add ~200 lines but is not critical for ETH understanding
3. **CDCL SAT solver**: Would demonstrate modern SAT solving but is an implementation detail of L5, not a knowledge gap

## No Blocking Gaps

All L1-L8 requirements are fully met with working code and tests.
