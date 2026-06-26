#ifndef COURCELLE_H
#define COURCELLE_H

/**
 * mini-courcelle-theorem-mso
 *
 * Courcelle's Theorem (1990): Every graph property definable in Monadic
 * Second-Order Logic (MSO) can be decided in linear time on graphs of
 * bounded treewidth.
 *
 * Reference: Courcelle, B. "The monadic second-order logic of graphs I.
 * Recognizable sets of finite graphs." Information and Computation 85(1), 1990.
 *
 * Key concept: MSO extends first-order logic with quantification over
 * sets of vertices/edges. This gives enough expressiveness to define
 * NP-hard properties while retaining FPT tractability by treewidth.
 */

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>

/* ================================================================
 * L1: Core Definitions — MSO Formula Syntax
 *
 * Monadic Second-Order Logic (MSO) on graphs has two types of variables:
 *   - First-order variables: range over individual vertices
 *   - Monadic second-order variables: range over SETS of vertices
 *
 * Syntax: φ ::= x=y | adj(x,y) | X(x) | φ∧φ | φ∨φ | ¬φ | ∃x.φ | ∃X.φ | ∀x.φ | ∀X.φ
 * ================================================================ */

typedef enum {
    /* Atomic formulas */
    MSO_VAR,        /* X(x): variable x is in set X */
    MSO_EQ,         /* x = y: vertex equality */
    MSO_EDGE,       /* adj(x,y): adjacency relation */
    MSO_VERTEX,     /* V(x): x is a vertex (always true on V) */
    /* Boolean connectives */
    MSO_AND,        /* φ₁ ∧ φ₂ */
    MSO_OR,         /* φ₁ ∨ φ₂ */
    MSO_NOT,        /* ¬φ */
    MSO_IMPLIES,    /* φ₁ → φ₂ (derived: ¬φ₁ ∨ φ₂) */
    MSO_IFF,        /* φ₁ ↔ φ₂ */
    /* First-order quantifiers */
    MSO_EXISTS,     /* ∃x.φ */
    MSO_FORALL,     /* ∀x.φ */
    /* Monadic second-order quantifiers */
    MSO_MS_EXISTS,  /* ∃X.φ (monadic second-order) */
    MSO_MS_FORALL,  /* ∀X.φ */
    /* Set operations (derived, for EMSOL) */
    MSO_SUBSET,     /* X ⊆ Y */
    MSO_SET_EQ,     /* X = Y */
    MSO_MEMBER,     /* x ∈ X (same as MSO_VAR) */
    /* Edge-set quantifiers (MSO₂ extension) */
    MSO_E_EDGE,     /* incidence: edge e connects x and y */
    MSO_E_EXISTS,   /* ∃e.φ for edge variables */
    /* Constants */
    MSO_TRUE_CONST, /* ⊤ */
    MSO_FALSE_CONST /* ⊥ */
} MSOOp;

/* Variable classification in MSO */
typedef enum {
    MSO_VARTYPE_FIRST_ORDER,   /* Individual vertices */
    MSO_VARTYPE_MONADIC_SET,   /* Sets of vertices (MSO₁) */
    MSO_VARTYPE_EDGE_SET       /* Sets of edges (MSO₂) */
} MSOVarType;

/* A single variable binding in an MSO formula */
typedef struct MSOVariable {
    int         var_id;         /* Unique variable identifier */
    MSOVarType  type;           /* First-order or monadic (set) variable */
    bool        is_bound;       /* True if bound by a quantifier */
    char        name[8];        /* Human-readable name like "x1", "X2" */
} MSOVariable;

/* MSO Formula as an Abstract Syntax Tree (AST)
 *
 * This is the core data structure. Every MSO formula is a tree where:
 * - Leaves are atomic formulas (MSO_VAR, MSO_EQ, MSO_EDGE, MSO_VERTEX)
 * - Internal nodes are connectives or quantifiers
 * - Quantifier nodes bind a variable in their child subtree
 */
typedef struct MSOFormula {
    MSOOp            op;           /* Operator / connective type */
    struct MSOFormula* left;       /* Left child (body for quantifiers) */
    struct MSOFormula* right;      /* Right child (for binary connectives) */
    int              var_id;       /* Variable for atomic/quantifier nodes */
    MSOVarType       var_type;     /* Type of the variable (FO or MS) */
    bool             is_free;      /* True if variable is free in this formula */
    int              depth;        /* Nesting depth of this subformula */
    int              size;         /* Number of nodes in this subformula */
    /* For EMSOL optimization formulas */
    double           weight;       /* Weight coefficient (for linear evaluation) */
    bool             is_maximize;  /* Maximization (true) vs minimization (false) */
} MSOFormula;

/* ================================================================
 * L1: Core Definitions — Graphs as Relational Structures
 *
 * In Courcelle's framework, a graph G = (V, E) is viewed as a
 * relational structure with universe V and binary relation E ⊆ V×V.
 * For labeled graphs, we add unary predicates P_a for each label a.
 * ================================================================ */

/* Vertex-labeled graph (supports MSO with unary predicates) */
typedef struct {
    int     n_vertices;       /* |V| */
    int     n_edges;          /* |E| */
    int     n_labels;         /* Number of distinct vertex labels */
    int**   adj;              /* Adjacency matrix: adj[u][v] = 1 if edge exists */
    int*    labels;           /* Vertex labels: labels[v] ∈ {0, ..., n_labels-1} */
    char**  label_names;      /* Symbolic names for labels */
    int*    degree;           /* Degree of each vertex */
    bool    is_directed;      /* True for directed graphs */
} MSOGraph;

/* ================================================================
 * L1: Core Definitions — Tree Decomposition and Treewidth
 *
 * A tree decomposition of G=(V,E) is a pair (T, β) where:
 *   T = (I, F) is a tree with nodes I
 *   β: I → 2^V maps each i∈I to a bag β(i) ⊆ V
 * Conditions:
 *   1. ∪_{i∈I} β(i) = V                    (vertex coverage)
 *   2. ∀{u,v}∈E, ∃i∈I: {u,v} ⊆ β(i)       (edge coverage)
 *   3. ∀v∈V, {i∈I : v∈β(i)} is connected  (connectedness / interpolation)
 *
 * Treewidth: tw(G) = min_{(T,β)} max_{i∈I} |β(i)| - 1
 * ================================================================ */

/* A bag in a tree decomposition */
typedef struct {
    int     bag_id;           /* Node index in the tree */
    int     size;             /* |β(i)| — number of vertices in bag */
    int*    vertices;         /* Array of vertex indices in the bag */
    int     parent_bag;       /* Parent bag in rooted tree (-1 for root) */
    int     n_children;       /* Number of child bags */
    int*    children;         /* Indices of child bags */
} TreeBag;

/* Tree decomposition structure */
typedef struct {
    int       n_bags;         /* Number of bags (nodes in the decomposition tree) */
    int       width;          /* Treewidth: max bag size - 1 */
    int       root_bag;       /* Index of root bag */
    TreeBag*  bags;           /* Array of all bags */
    int       n_vertices;     /* Number of vertices in original graph */
    /* For nice tree decomposition */
    bool      is_nice;        /* True if this is a nice tree decomposition */
} TreeDecomp;

/* Nice tree decomposition node types.
 * A nice TD has four types of nodes:
 *   - Leaf:    bag has exactly 1 vertex
 *   - Introduce: bag = child bag ∪ {v}
 *   - Forget:    bag = child bag \ {v}
 *   - Join:      bag = child1 bag = child2 bag, with 2 children
 */
typedef enum {
    NICE_LEAF,
    NICE_INTRODUCE,
    NICE_FORGET,
    NICE_JOIN
} NiceNodeType;

/* ================================================================
 * L1: Core Definitions — MSO Evaluation Context
 *
 * To evaluate an MSO formula φ on a graph G, we need:
 *   - An assignment σ mapping free variables to vertices/sets
 *   - The graph structure for relation evaluation
 *
 * Courcelle's theorem says evaluation is FPT in |φ| + tw(G).
 * ================================================================ */

/* Assignment of a single variable to its value */
typedef struct {
    int    var_id;            /* Variable identifier */
    bool   is_set;            /* True = monadic set variable, False = FO variable */
    int    vertex_value;      /* Value for FO variables (vertex index, -1 if unused) */
    int*   set_members;       /* Membership bitmap for set variables */
    int    n_vertices;        /* Size of the bitmap (needed for evaluation) */
} MSOAssignment;

/* Evaluation context bundles the graph and variable assignment */
typedef struct {
    const MSOGraph*       graph;          /* The graph being evaluated on */
    MSOAssignment*        assignments;    /* Array of variable assignments */
    int                   n_assignments;  /* Number of assigned variables */
} MSOEvalContext;

/* ================================================================
 * L4: Courcelle's Theorem — Statement and Constants
 * ================================================================ */

/* Known bounds and constants from Courcelle's theorem */
#define COURCELLE_COMPLEXITY_CLASS "FPT"
#define COURCELLE_PARAMETER        "treewidth + |φ|"

/* The constant factor f(|φ|, tw) is a tower of exponentials in the
 * worst case (height proportional to quantifier alternation depth).
 * Frick & Grohe (2004) proved this is necessarily so:
 * MSO on trees is not elementary. */

/* ================================================================
 * Function Declarations — Grouped by Knowledge Level
 * ================================================================ */

/* ---- L1: MSO Formula Construction ---- */

/** Create an atomic MSO formula (variable, equality, edge, vertex) */
MSOFormula* mso_create_atom(MSOOp op, int var_id, MSOVarType vtype);

/** Create a binary connective formula (AND, OR, IMPLIES, IFF) */
MSOFormula* mso_create_binary(MSOOp op, MSOFormula* left, MSOFormula* right);

/** Create a unary connective (NOT) */
MSOFormula* mso_create_unary(MSOOp op, MSOFormula* child);

/** Create a quantifier formula (∃x, ∀x, ∃X, ∀X) */
MSOFormula* mso_create_quantifier(MSOOp op, int var_id, MSOVarType vtype,
                                   MSOFormula* body);

/** Deep-copy an MSO formula (recursive structural copy) */
MSOFormula* mso_clone(const MSOFormula* f);

/** Free an MSO formula and all its children (post-order traversal) */
void mso_free(MSOFormula* f);

/** Pretty-print an MSO formula with standard logical notation */
void mso_print(const MSOFormula* f);

/** Print formula in LaTeX math notation for documentation */
void mso_print_latex(const MSOFormula* f);

/* ---- L2: MSO Formula Analysis ---- */

/** Count the number of quantifier occurrences (both FO and MS) */
int mso_count_quantifiers(const MSOFormula* f);

/** Count the number of monadic second-order quantifier alternations.
 *  Alternation depth is key to the non-elementary tower height in Courcelle. */
int mso_quantifier_alternation_depth(const MSOFormula* f);

/** Check if formula is in EMSOL form: ∃X₁...∃Xₙ.ψ where ψ has no MS quantifiers */
bool mso_is_emsol(const MSOFormula* f);

/** Check if formula is purely first-order (no MS quantifiers or variables) */
bool mso_is_first_order(const MSOFormula* f);

/** Get the set of free variables in the formula.
 *  Returns the count; stores variable IDs in the provided array. */
int mso_free_variables(const MSOFormula* f, int* var_ids, int max_vars);

/** Compute the size (number of nodes) of the formula tree */
int mso_size(const MSOFormula* f);

/** Compute the maximum depth of quantifier nesting */
int mso_quantifier_depth(const MSOFormula* f);

/** Check if formula is a sentence (no free variables) */
bool mso_is_sentence(const MSOFormula* f);

/** Substitute a free variable with another variable ID throughout the formula */
MSOFormula* mso_substitute(MSOFormula* f, int old_var, int new_var);

/* ---- L3: Graph Operations ---- */

/** Create a graph with n vertices, optionally directed */
MSOGraph* msg_create(int n, bool directed);

/** Free graph memory */
void msg_free(MSOGraph* g);

/** Add an undirected edge between u and v */
void msg_add_edge(MSOGraph* g, int u, int v);

/** Add a directed edge from u to v */
void msg_add_directed_edge(MSOGraph* g, int u, int v);

/** Set label for vertex v */
void msg_set_label(MSOGraph* g, int v, int label, const char* name);

/** Get the degree of vertex v */
int msg_degree(const MSOGraph* g, int v);

/** Check if edge exists between u and v */
bool msg_has_edge(const MSOGraph* g, int u, int v);

/** Compute graph density: 2|E| / (|V|(|V|-1)) for undirected */
double msg_density(const MSOGraph* g);

/** Print adjacency matrix for debugging */
void msg_print(const MSOGraph* g);

/** Create a complete graph on n vertices (K_n) */
MSOGraph* msg_create_complete(int n);

/** Create a cycle graph on n vertices (C_n) */
MSOGraph* msg_create_cycle(int n);

/** Create a path graph on n vertices (P_n) */
MSOGraph* msg_create_path(int n);

/** Create a grid graph with rows x cols vertices */
MSOGraph* msg_create_grid(int rows, int cols);

/** Create a random graph with n vertices and edge probability p */
MSOGraph* msg_create_random(int n, double p, uint64_t seed);

/* ---- L3: Tree Decomposition Operations ---- */

/** Create a tree decomposition structure */
TreeDecomp* td_create(int n_bags, int n_vertices, int max_bag_size);

/** Free a tree decomposition */
void td_free(TreeDecomp* td);

/** Set the vertices of bag i */
void td_set_bag(TreeDecomp* td, int bag_id, const int* vertices, int size);

/** Set parent-child relationship in the decomposition tree */
void td_set_parent(TreeDecomp* td, int child_bag, int parent_bag);

/** Validate a tree decomposition satisfies all 3 conditions.
 *  Returns true and sets *violation_reason on failure. */
bool td_validate(const TreeDecomp* td, const MSOGraph* g,
                 const char** violation_reason);

/** Get the treewidth of a tree decomposition (max bag size - 1) */
int td_treewidth(const TreeDecomp* td);

/** Convert an arbitrary tree decomposition to a nice one.
 *  Nice: each node has ≤2 children, and adjacent bags differ by ≤1 vertex. */
TreeDecomp* td_to_nice(const TreeDecomp* td);

/** Build tree decomposition of a tree (pathwidth ≤ treewidth).
 *  Trees have treewidth 1. */
TreeDecomp* td_from_tree(const MSOGraph* tree);

/** Build tree decomposition of a cycle (treewidth 2).
 *  Cycles have treewidth = 2. */
TreeDecomp* td_from_cycle(const MSOGraph* cycle);

/** Build tree decomposition using greedy elimination ordering.
 *  This is an upper-bound heuristic; not guaranteed optimal.
 *  Implements the minimum-degree heuristic for treewidth upper bound. */
TreeDecomp* td_from_elimination(const MSOGraph* g);

/** Build a "trivial" tree decomposition (one bag with all vertices).
 *  Always valid, gives treewidth = n-1. */
TreeDecomp* td_trivial(const MSOGraph* g);

/** Print tree decomposition structure */
void td_print(const TreeDecomp* td);

/** Verify that nice TD has exactly the specified properties */
bool td_verify_nice(const TreeDecomp* td);

/* ---- L4: Courcelle's Theorem Implementation ---- */

/** Courcelle's theorem decision procedure skeleton.
 *  Given MSO sentence φ and graph G with td of width k,
 *  decides if G ⊨ φ in FPT time parameterized by |φ| + k.
 *
 *  Algorithm: bottom-up DP on nice tree decomposition,
 *  maintaining for each bag the set of assignments that make φ true
 *  on the subgraph induced by the bag's subtree.
 *
 *  Returns: true if G satisfies φ, false otherwise.
 *  Complexity: O(f(|φ|, k) · |V|) where f is computable.
 */
bool courcelle_evaluate(const MSOFormula* phi, const MSOGraph* g,
                        const TreeDecomp* td);

/** Courcelle's theorem for EMSOL optimization.
 *  Given an EMSOL formula φ with a linear evaluation term,
 *  find the optimal value (min or max) over all satisfying assignments.
 *
 *  φ is of form: opt_{X₁,...,Xₙ} { Σ wᵢ|Xᵢ| : G ⊨ ψ(X₁,...,Xₙ) }
 *  where ψ is first-order and wᵢ are integer weights.
 */
double courcelle_emsol_optimize(const MSOFormula* phi, const MSOGraph* g,
                                const TreeDecomp* td, bool maximize);

/** Courcelle's theorem for enumeration.
 *  Enumerate all satisfying assignments of free variables.
 *  Returns number of solutions found; stores them in output array. */
int courcelle_enumerate(const MSOFormula* phi, const MSOGraph* g,
                        const TreeDecomp* td, int** solutions, int max_solutions);

/** Print the formal statement of Courcelle's theorem with references */
void courcelle_print_theorem(void);

/** Print Courcelle's theorem for EMSOL optimization problems */
void courcelle_print_theorem_emsol(void);

/** Print the Frick-Grohe (2004) non-elementary lower bound */
void courcelle_print_lower_bound(void);

/* ---- L5: Dynamic Programming on Tree Decomposition ---- */

/** Compute the characteristic (set of satisfying assignments at a bag).
 *  Used by bottom-up DP. For each bag i, characteristic[i] is the set
 *  of assignments on bag vertices that extend to a full satisfying
 *  assignment on the subgraph induced below bag i. */
int** courcelle_compute_characteristics(const MSOFormula* phi,
                                         const MSOGraph* g,
                                         const TreeDecomp* td,
                                         int* n_chars);

/** Free a characteristics array */
void courcelle_free_characteristics(int** chars, int n_chars);

/** Leaf operation: initialize DP table for a leaf bag */
void courcelle_leaf_op(const MSOFormula* phi, const MSOGraph* g,
                       int bag_vertices[], int bag_size, bool* dp_table);

/** Introduce operation: add vertex v to bag, update DP */
void courcelle_introduce_op(const MSOFormula* phi, const MSOGraph* g,
                            int old_bag[], int old_size,
                            int new_bag[], int new_size,
                            int introduced_v, bool* old_dp, bool* new_dp);

/** Forget operation: remove vertex v from bag, update DP */
void courcelle_forget_op(const MSOFormula* phi, const MSOGraph* g,
                         int old_bag[], int old_size,
                         int new_bag[], int new_size,
                         int forgotten_v, bool* old_dp, bool* new_dp);

/** Join operation: merge two DP tables for identical bags */
void courcelle_join_op(const MSOFormula* phi, const MSOGraph* g,
                       int bag[], int bag_size,
                       bool* left_dp, bool* right_dp, bool* result_dp);

/* ---- L6: Canonical Problems Encoded in MSO ---- */

/** Create MSO formula for k-Colorability:
 *  ∃C₁...∃Cₖ: partition(V) ∧ ∀x,y: adj(x,y) → ¬∧_{i=1}^{k}(Cᵢ(x) ∧ Cᵢ(y)) */
MSOFormula* mso_formula_k_colorability(int k);

/** Create MSO formula for Vertex Cover (size ≤ k):
 *  ∃S: ∀x,y: adj(x,y) → (S(x) ∨ S(y)) */
MSOFormula* mso_formula_vertex_cover(void);

/** Create MSO formula for Dominating Set (size ≤ k):
 *  ∃D: ∀x: D(x) ∨ ∃y(D(y) ∧ adj(x,y)) */
MSOFormula* mso_formula_dominating_set(void);

/** Create MSO formula for Independent Set:
 *  ∃I: ∀x,y: (I(x) ∧ I(y)) → ¬adj(x,y) */
MSOFormula* mso_formula_independent_set(void);

/** Create MSO formula for Clique of size k:
 *  ∃C: (|C| ≥ k) ∧ ∀x,y∈C: x≠y → adj(x,y) */
MSOFormula* mso_formula_clique(int k);

/** Create MSO formula for Hamiltonian Cycle:
 *  ∃E'⊆E: E' forms a single cycle visiting all vertices */
MSOFormula* mso_formula_hamiltonian_cycle(void);

/** Create MSO formula for Feedback Vertex Set:
 *  ∃F: G\F is acyclic (there is no cycle in V\F) */
MSOFormula* mso_formula_feedback_vertex_set(void);

/** Create MSO formula for Connectedness:
 *  ∀X: [(∃x:X(x)) ∧ (∀x:X(x) → (subgraph on X is not disconnected))] → X=V */
MSOFormula* mso_formula_connected(void);

/** Create EMSOL formula for Minimum Vertex Cover with weights */
MSOFormula* mso_formula_min_vertex_cover_emsol(void);

/* ---- L7: Applications ---- */

/** Check if a database join query has bounded treewidth.
 *  The Gaifman graph of a database schema captures join structure.
 *  Bounded treewidth → efficient query evaluation. */
bool app_db_query_treewidth(const MSOGraph* gaifman_graph, int* tw);

/** Verify graph database constraint expressed in MSO.
 *  Many XML Schema and graph database constraints are MSO-definable. */
bool app_check_graph_constraint(const MSOFormula* constraint,
                                 const MSOGraph* graph_db);

/** Check if a social network has a k-dominating influencer set.
 *  Influencers = dominating set in the follower graph. */
bool app_find_influencers(const MSOGraph* social_network, int k);

/** Verify a program's control flow graph property using MSO.
 *  Many program analyses reduce to MSO model checking on CFGs. */
bool app_verify_cfg_property(const MSOGraph* cfg, const MSOFormula* property);

/* ---- L8: Advanced ---- */

/** Compute the non-elementary tower height for a given formula.
 *  Frick & Grohe (2004): MSO model checking on trees requires
 *  tower of exponentials of height proportional to alternation depth. */
int advanced_tower_height(const MSOFormula* phi);

/** Check if formula is in the guarded fragment of MSO.
 *  Guarded MSO has better algorithmic properties. */
bool advanced_is_guarded_mso(const MSOFormula* phi);

/** Compute the clique-width of a graph (upper bound via parse tree).
 *  Clique-width generalizes treewidth; CMSO is tractable on bounded cw. */
int advanced_clique_width_upper_bound(const MSOGraph* g);

/* ---- Utility ---- */

/** Get a human-readable string for an MSO operator */
const char* mso_op_name(MSOOp op);

/* ---- Cross-module functions (defined in mso_eval.c) ---- */

/** Full Courcelle evaluator using DP on tree decomposition.
 *  Returns true if G ⊨ φ. */
bool mso_evaluate_full(const MSOFormula* phi, const MSOGraph* g,
                       const TreeDecomp* td);

/** EMSOL optimization via DP: find min/max weight assignment. */
double mso_emsol_optimize_full(const MSOFormula* phi, const MSOGraph* g,
                                const TreeDecomp* td, bool maximize);

/** Compute treewidth upper bound via min-degree elimination heuristic. */
int mso_treewidth_upper_bound(const MSOGraph* g);

/** Brute-force MSO verification on small graphs (≤12 vertices).
 *  Ground-truth oracle for testing. */
bool mso_brute_force_verify(const MSOFormula* phi, const MSOGraph* g);

/* ---- Cross-module functions (defined in courcelle_apps.c) ---- */

/** Print the full parameterized complexity landscape for MSO. */
void app_print_parameterized_map(void);

/** Print Bodlaender's theorem statement. */
void app_print_bodlaender_theorem(void);

/** Check if a graph is a tree and compute its height. */
bool app_is_phylogenetic_tree(const MSOGraph* g, int* height);

/** Check if CSP instance has tractable treewidth. */
bool app_csp_treewidth_tractable(const MSOGraph* primal_graph, int* tw);

/** Check if XML query is tractable on tree-structured document. */
bool app_xml_query_tractable(const MSOGraph* xml_tree, int query_depth);

#endif /* COURCELLE_H */