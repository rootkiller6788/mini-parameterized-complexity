# Write C file with proper escaping
# In this Python file, we use raw strings so \n stays as \n
# For C printf, we write exactly what should appear

import os
BASE = r"F:\nano-everything\mini-theory-of-computation\7. mini-parameterized-complexity\mini-treewidth-pathwidth"

def write_file(relpath, content):
    path = os.path.join(BASE, relpath)
    with open(path, "w", encoding="utf-8") as f:
        f.write(content)
    print(f"{relpath}: {content.count(chr(10))} lines")

# pathwidth.c — full rewrite with raw strings
write_file("src/pathwidth.c", r"""#include "pathwidth.h"
#include "treewidth.h"
#include "tw_dp.h"
#include <string.h>
#include <math.h>

static int cmp_int(const void* a, const void* b) { return (*(int*)a)-(*(int*)b); }

PathDecomposition* pd_create(void) { return calloc(1, sizeof(PathDecomposition)); }

void pd_free(PathDecomposition* pd) {
    if (!pd) return;
    PathNode* cur = pd->head;
    while (cur) { PathNode* nxt = cur->next; free(cur->bag); free(cur); cur = nxt; }
    free(pd);
}

PathNode* pd_add_node(PathDecomposition* pd, int* bag, int bag_size) {
    if (!pd || !bag || bag_size <= 0) return NULL;
    PathNode* nd = calloc(1, sizeof(PathNode));
    if (!nd) return NULL;
    nd->id = pd->num_nodes++;
    nd->bag = malloc(bag_size * sizeof(int));
    memcpy(nd->bag, bag, bag_size * sizeof(int));
    qsort(nd->bag, bag_size, sizeof(int), cmp_int);
    nd->bag_size = bag_size;
    int w = bag_size - 1;
    if (w > pd->width) pd->width = w;
    if (!pd->head) { pd->head = pd->tail = nd; }
    else { pd->tail->next = nd; nd->prev = pd->tail; pd->tail = nd; }
    return nd;
}

int pd_get_width(const PathDecomposition* pd) { return pd ? pd->width : -1; }

void pd_print(const PathDecomposition* pd) {
    if (!pd) { printf("PathDecomposition(NULL)\n"); return; }
    printf("PathDecomposition: width=%d nodes=%d n=%d\n",
           pd->width, pd->num_nodes, pd->n_vertices);
}

void pd_print_detailed(const PathDecomposition* pd) {
    if (!pd) return;
    pd_print(pd);
    for (PathNode* n = pd->head; n; n = n->next) {
        printf("  node_%d: bag=[", n->id);
        for (int j = 0; j < n->bag_size; j++) {
            if (j) printf(",");
            printf("%d", n->bag[j]);
        }
        printf("]\n");
    }
}

TreeDecomposition* pd_to_td(const PathDecomposition* pd) {
    if (!pd || !pd->head) return NULL;
    TreeDecomposition* td = td_create();
    td->n_vertices = pd->n_vertices;
    td->width = pd->width;
    TDNode* prev = NULL;
    for (PathNode* pn = pd->head; pn; pn = pn->next) {
        TDNode* tn = td_create_node(td, pn->bag, pn->bag_size, TD_INTRODUCE);
        if (prev) td_add_child(prev, tn);
        prev = tn;
    }
    if (td->all_nodes && td->num_nodes > 0) td->root = td->all_nodes[0];
    return td;
}

PathDecomposition* td_to_pd(const TreeDecomposition* td) {
    if (!td || !td->root) return NULL;
    for (int i = 0; i < td->num_nodes; i++)
        if (td->all_nodes[i]->num_children > 1) return NULL;
    PathDecomposition* pd = pd_create();
    pd->n_vertices = td->n_vertices;
    TDNode* cur = td->root;
    while (cur) {
        pd_add_node(pd, cur->bag, cur->bag_size);
        cur = (cur->num_children > 0) ? cur->children[0] : NULL;
    }
    return pd;
}
""")
print("pathwidth.c part 1 written (raw strings)")
