#ifndef TREE_DECOMPOSITION_H
#define TREE_DECOMPOSITION_H
#include "bidimensionality.h"

/* ================================================================
 * L1: Tree Decomposition — Robertson & Seymour (1986)
 *
 * A tree decomposition of G=(V,E) is (T, bags) where:
 *   (T1) Every vertex is in some bag
 *   (T2) Every edge has both endpoints in some bag
 *   (T3) Bags containing any vertex form a connected subtree of T
 *
 * Width = max|bag| - 1.  Treewidth tw(G) = min width.
 *
 * L4: Treewidth is the cornerstone of bidimensionality theory.
 * Grid Minor Theorem: any planar graph with tw ≥ c·k has a k×k grid minor.
 * ================================================================ */

/* ---------- Tree decomposition node types ---------- */
typedef enum {
    TD_LEAF,       /* no children, |bag| = 1 */
    TD_INTRODUCE,  /* one child, bag = child_bag ∪ {new_v} */
    TD_FORGET,     /* one child, bag = child_bag \ {forgotten_v} */
    TD_JOIN,       /* two children, bag = child1_bag = child2_bag */
    TD_GENERAL     /* arbitrary bag (before nice-ification) */
} TDNodeType;

/* ---------- A single bag/node in the tree decomposition ---------- */
typedef struct {
    int id;                 /* node identifier */
    TDNodeType type;        /* node type (for nice TD) */
    int bag_size;           /* |X_t| */
    int* bag;               /* X_t: vertices in this bag */
    int special_vertex;     /* the introduced/forgotten vertex (for nice TD) */
    int n_children;         /* number of children in the TD tree */
    int* children;          /* child node ids */
} TDNode;

/* ---------- Full tree decomposition ---------- */
typedef struct {
    int n_nodes;            /* number of nodes in tree T */
    int n_vertices;         /* number of vertices in original graph G */
    TDNode* nodes;          /* array of all nodes */
    int* parent;            /* parent of each node (-1 for root) */
    int root;               /* root node index */
    int width;              /* treewidth = max|bag| - 1 */
    int is_nice;            /* 1 if nice tree decomposition */
    Graph* original_graph;  /* the graph G */
} TreeDecomposition;

/* ---------- L3: DP state encodings for bounded-treewidth algorithms ---------- */

/* For Vertex Cover: each bag vertex is either 0 (not in cover) or 1 (in cover) */
typedef struct {
    int* assignment;        /* length = bag_size: 0 or 1 for each vertex in bag */
    int cost;               /* total vertices in cover so far */
    int is_valid;           /* 1 if this assignment is valid */
} VCState;

/* For Dominating Set: each bag vertex:
 *   0 = not in DS, not yet dominated (must be dominated from outside bag)
 *   1 = not in DS, already dominated
 *   2 = in the dominating set */
typedef struct {
    int* assignment;        /* length = bag_size: 0, 1, or 2 */
    int cost;               /* number of vertices in DS */
    int is_valid;
} DSState;

/* For Feedback Vertex Set: each bag vertex is 0 (keep) or 1 (delete) */
typedef struct {
    int* assignment;
    int cost;
    int is_valid;
} FVSState;

/* ---------- Treewidth Computation (L5: Algorithms) ---------- */

/* Create a tree decomposition from a graph using elimination ordering heuristic */
TreeDecomposition* td_create_from_elimination(const Graph* g, int target_width);

/* Create a tree decomposition for a grid graph exactly */
TreeDecomposition* td_create_grid(int rows, int cols);

/* Create tree decomposition from a BFS layer structure */
TreeDecomposition* td_create_from_layers(const Graph* g, int n_layers, int* layer_map);

/* Convert any tree decomposition to nice form (for DP) */
TreeDecomposition* td_convert_to_nice(TreeDecomposition* td);

/* Free a tree decomposition */
void td_free(TreeDecomposition* td);

/* Verify that a tree decomposition is valid */
int td_verify(const TreeDecomposition* td);

/* Get the width of a tree decomposition */
int td_get_width(const TreeDecomposition* td);

/* Print a tree decomposition for debugging */
void td_print(const TreeDecomposition* td);

/* ---------- L5: DP on Nice Tree Decompositions ---------- */

/* Vertex Cover DP on nice tree decomposition */
int td_dp_vertex_cover(const TreeDecomposition* td, int** solution);

/* Dominating Set DP on nice tree decomposition */
int td_dp_dominating_set(const TreeDecomposition* td, int** solution);

/* Independent Set DP on nice tree decomposition */
int td_dp_independent_set(const TreeDecomposition* td, int** solution);

/* Feedback Vertex Set DP on nice tree decomposition */
int td_dp_fvs(const TreeDecomposition* td, int** solution);

/* Longest Path DP on nice tree decomposition (parameterized by length) */
int td_dp_longest_path(const TreeDecomposition* td, int target_length, int** solution);

/* ---------- L4: Treewidth Lower/Upper Bounds ---------- */

/* Lower bound from max degree */
int td_lower_bound_degree(const Graph* g);

/* Lower bound from clique number */
int td_lower_bound_clique(const Graph* g);

/* Lower bound from grid minor size (Grid Minor Theorem) */
int td_lower_bound_grid_minor(const Graph* g);

/* Upper bound from elimination ordering */
int td_upper_bound_elimination(const Graph* g);

/* Bodlaender's theorem: treewidth is FPT (informational bound) */
int td_bodlaender_fpt_bound(int tw, int n);

#endif