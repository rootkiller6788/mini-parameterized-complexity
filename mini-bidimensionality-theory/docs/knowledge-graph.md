# Knowledge Graph — Bidimensionality Theory

## L1: Definitions
- Bidimensional problem (minor-bidimensional, contraction-bidimensional)
- Grid minor, wall graph
- Tree decomposition, treewidth
- Branch decomposition, branchwidth
- Carving decomposition
- Minor operations (edge deletion, vertex deletion, edge contraction)
- Minor-closed / contraction-closed graph properties
- Parameterized problem instances
- Baker layers (BFS layering)

## L2: Core Concepts
- Parameter-treewidth duality
- Grid Minor Theorem (tw ⇔ grid minor)
- Win-win approach for subexponential FPT
- Bidimensionality meta-theorem (Demaine et al.)
- Baker's shifting technique for EPTAS
- Linear kernelization on planar graphs
- Subexponential parameterized complexity
- Finite integer index (FII) property
- H-minor-free graph classes
- Nice tree decomposition (4 node types)

## L3: Mathematical Structures
- Graph adjacency matrix/degree arrays (Graph struct)
- Grid graph with minor operations (GridMinor struct)
- Wall graph (WallGraph struct)
- Tree decomposition with bag nodes (TreeDecomposition struct)
- Nice tree decomposition (TDNodeType: LEAF/INTRODUCE/FORGET/JOIN)
- Branch decomposition with ternary tree (BranchDecomposition struct)
- Edge cut / mid-set (EdgeCut struct)
- BFS layer structure (BFSLayers struct)
- Crown decomposition (CrownDecomposition struct)
- Minor model sequences (MinorModel struct)

## L4: Fundamental Theorems
- Grid Minor Theorem (Robertson & Seymour, 1986-2004)
- Bidimensionality Meta-Theorem (Demaine, Fomin, Hajiaghayi, Thilikos, 2005)
- Demaine-Hajiaghayi extension to H-minor-free graphs
- Bodlaender's Theorem: Treewidth is FPT
- Robertson-Seymour branchwidth-treewidth relation: bw ≤ tw+1 ≤ floor(3bw/2)
- Baker's Theorem: EPTAS for planar graph problems
- Linear kernel meta-theorem (Bodlaender, Fomin et al., 2009)
- Nemhauser-Trotter kernelization for Vertex Cover
- Chekuri-Chuzhoy polynomial grid-minor bound
- Excluded Grid Theorem

## L5: Algorithms
- Vertex Cover DP on nice tree decomposition (O(2^tw * n))
- Dominating Set DP on nice tree decomposition (O(3^tw * n))
- Independent Set DP on tree decomposition
- Feedback Vertex Set DP on tree decomposition
- Longest Path DP on tree decomposition
- Baker's BFS layering + layer removal
- Baker EPTAS for Vertex Cover, Dominating Set, Independent Set
- Win-win decision framework (pfpt_make_decision)
- Subexponential FPT for VC, DS, FVS, LP on planar graphs
- Kernelization reduction rules (degree-1, degree-2, high-degree, crown)

## L6: Canonical Problems
- Planar Vertex Cover
- Planar Dominating Set
- Planar Feedback Vertex Set
- Planar Longest Path / k-Path
- Planar Odd Cycle Transversal
- Planar Cycle Packing
- Planar Connected Vertex Cover
- Planar Min Bisection
- Planar Feedback Arc Set

## L7: Applications
- VLSI circuit design (planar graph algorithms)
- Road network optimization
- Facility location on planar maps
- Wireless sensor network coverage (dominating set)
- Bioinformatics (phylogenetic tree reconciliation)

## L8: Advanced Topics
- H-minor-free graph bidimensionality (Demaine-Hajiaghayi)
- Apex-minor-free Eppstein bounds
- Meta-kernelization for bidimensional problems
- Chekuri-Chuzhoy polynomial excluded grid theorem
- Directed bidimensionality (Dawar et al.)

## L9: Research Frontiers
- Bidimensionality for directed graphs (open)
- Parameterized approximation beyond planar graphs
- Lossy kernelization for bidimensional problems
- Bidimensionality in geometric intersection graphs
- Quantum parameterized complexity
