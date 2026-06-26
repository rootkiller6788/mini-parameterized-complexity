#include "../include/fpt_tractability.h"
#include <stdio.h>
int main(void) {
    printf("=== FPT Complexity Analysis ===\n\n");
    fpt_print_runtime_table();
    printf("\nExample: VC with 2^k * n algorithm\n");
    printf("k=5, n=100: 2^5 * 100^2 = %.0f\n", fpt_fk_2k(5) * fpt_poly_n2(100));
    printf("k=10, n=100: 2^10 * 100^2 = %.0f\n", fpt_fk_2k(10) * fpt_poly_n2(100));
    printf("k=20, n=100: 2^20 * 100^2 = %.0f\n", fpt_fk_2k(20) * fpt_poly_n2(100));
    printf("k=30, n=100: 2^30 * 100^2 = %.0f\n", fpt_fk_2k(30) * fpt_poly_n2(100));
    printf("\nFPT means the exponential is only in k, not n!\n");
    param_hierarchy_print();
    return 0;
}