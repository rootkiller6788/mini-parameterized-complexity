
import os
base = "F:/nano-everything/mini-theory-of-computation/7. mini-parameterized-complexity/mini-kernelization-theory"

# write kernel_graph.c
def write_file(relpath, lines):
    fpath = os.path.join(base, relpath)
    os.makedirs(os.path.dirname(fpath), exist_ok=True)
    with open(fpath, "w", encoding="utf-8") as f:
        f.write("
".join(lines) + "
")
    print(f"  {fpath}: {len(lines)} lines")

# Building the files line by line
print("Writing source files...")

kg_c = []
kg_c.append("#include "kernelization.h"")
kg_c.append("#include "kernel_graph.h"")
kg_c.append("#include <string.h>")
kg_c.append("#include <stdlib.h>")
kg_c.append("#include <limits.h>")
kg_c.append("")
kg_c.append("Hypergraph* hg_create(int universe, int max_edges, int max_size) {")
kg_c.append("    if (universe <= 0 || max_edges <= 0 || max_size <= 0) return NULL;")
kg_c.append("    Hypergraph* hg = calloc(1, sizeof(Hypergraph));")
kg_c.append("    if (!hg) return NULL;")
kg_c.append("    hg->universe_size = universe;")
kg_c.append("    hg->max_edge_size = max_size;")
kg_c.append("    hg->num_edges = 0;")
kg_c.append("    hg->edges = malloc(max_edges * sizeof(int*));")
kg_c.append("    hg->element_freq = calloc(universe, sizeof(int));")
kg_c.append("    hg->element_hit = calloc(universe, sizeof(bool));")
kg_c.append("    if (!hg->edges || !hg->element_freq || !hg->element_hit) {")
kg_c.append("        hg_free(hg); return NULL;")
kg_c.append("    }")
kg_c.append("    for (int i = 0; i < max_edges; i++) {")
kg_c.append("        hg->edges[i] = calloc(max_size + 1, sizeof(int));")
kg_c.append("        if (!hg->edges[i]) {")
kg_c.append("            for (int j = 0; j < i; j++) free(hg->edges[j]);")
kg_c.append("            hg_free(hg); return NULL;")
kg_c.append("        }")
kg_c.append("    }")
kg_c.append("    return hg;")
kg_c.append("}")
write_file("src/kernel_graph.c", kg_c)
print("Done")
