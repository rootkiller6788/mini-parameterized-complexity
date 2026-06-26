/*============================================================================
 * bench_composition.c — Micro-benchmarks for kernel lower bound operations
 *
 * Measures throughput of core operations: kernel bound queries,
 * composition checks, database lookups, and parameter bound verification.
 *==========================================================================*/

#include "kernel_lower_bounds.h"
#include "kernel_size_bound.h"
#include "or_composition.h"
#include <stdio.h>
#include <time.h>

static double now_sec(void) {
    return (double)clock() / (double)CLOCKS_PER_SEC;
}

int main(void) {
    printf("Kernel Lower Bounds — Micro-benchmarks\n");
    printf("======================================\n\n");

    const int ITERS = 500000;

    /* Benchmark 1: Kernel bound creation and query */
    double t0 = now_sec();
    int count = 0;
    for (int i = 0; i < ITERS; i++) {
        KernelBound* b = kb_create("k-CLIQUE", i % 1000, i % 50);
        if (kb_no_polynomial_kernel(b->problem_name, b->k)) count++;
        kb_free(b);
    }
    double t1 = now_sec();
    printf("Bench 1 (kb_create+query): %d iters in %.3fs (%.0f ops/s), count=%d\n",
           ITERS, t1 - t0, (double)ITERS / (t1 - t0), count);

    /* Benchmark 2: Composition proof verification */
    t0 = now_sec();
    int valid_count = 0;
    for (int i = 0; i < ITERS; i++) {
        CompositionProof* cp = cp_create(COMPOSE_OR, "A", "B", i % 50 + 2);
        cp->input_parameter = i % 100;
        cp->output_parameter = (i % 100) + 5;
        if (cp_verify(cp)) valid_count++;
        cp_free(cp);
    }
    t1 = now_sec();
    printf("Bench 2 (cp_create+verify): %d iters in %.3fs (%.0f ops/s), valid=%d\n",
           ITERS, t1 - t0, (double)ITERS / (t1 - t0), valid_count);

    /* Benchmark 3: Database operations */
    t0 = now_sec();
    for (int i = 0; i < ITERS / 10; i++) {
        KernelSizeDatabase* db = ksd_create();
        ksb_populate_known_bounds(db);
        KernelSizeRecord* r = ksd_lookup(db, "VERTEX COVER");
        if (r) valid_count++;
        ksd_free(db);
    }
    t1 = now_sec();
    printf("Bench 3 (ksd populate+lookup): %d iters in %.3fs (%.0f ops/s)\n",
           ITERS / 10, t1 - t0, (double)(ITERS / 10) / (t1 - t0));

    /* Benchmark 4: OR-composition validation */
    t0 = now_sec();
    for (int i = 0; i < ITERS / 50; i++) {
        ORComposition* c = orc_create("k-CLIQUE", i % 20 + 2);
        c->max_input_k = i % 30;
        c->composed_k = i % 30;
        c->composed_n = i * 10;
        c->or_property_holds = true;
        c->param_bound_holds = orc_check_param_bound(c, 3);
        c->polytime_constructible = true;
        bool ok = orc_verify(c);
        if (ok) (void)orc_bodlaender_yap_condition(c);
        orc_free(c);
    }
    t1 = now_sec();
    printf("Bench 4 (orc create+verify): %d iters in %.3fs (%.0f ops/s)\n",
           ITERS / 50, t1 - t0, (double)(ITERS / 50) / (t1 - t0));

    /* Benchmark 5: SETH barrier checks */
    t0 = now_sec();
    for (int i = 0; i < ITERS; i++) {
        ksb_violates_seth_barrier(i % 200 + 10, i % 10000, (i % 4) + 3);
    }
    t1 = now_sec();
    printf("Bench 5 (seth barrier): %d iters in %.3fs (%.0f ops/s)\n",
           ITERS, t1 - t0, (double)ITERS / (t1 - t0));

    printf("\nAll benchmarks complete.\n");
    return 0;
}
