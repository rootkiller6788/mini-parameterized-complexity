#include "eth.h"
#include "eth_history.h"
#include <stdio.h>
#include <stdlib.h>

/* Example 1: ETH/SETH Status Report
 *
 * Demonstrates the comprehensive status reporting of the Exponential
 * Time Hypothesis, including historical timeline, taxonomy of variants,
 * and implications for parameterized complexity.
 *
 * Build: make examples
 * Run:   build/example_example_eth_status
 */

int main(void) {
    printf("==============================================================\n");
    printf("  mini-exponential-time-hypothesis — Example 1\n");
    printf("  ETH/SETH Comprehensive Status Report\n");
    printf("==============================================================\n");

    /* Print ETH/SETH status */
    eth_print_status();

    /* Print implications for parameterized complexity */
    eth_print_implications();

    /* Print historical timeline */
    eth_print_timeline();

    /* Print taxonomy of ETH variants */
    eth_print_taxonomy();

    /* Verify consistency of the implication hierarchy */
    eth_verify_implications();

    printf("\n==============================================================\n");
    printf("  Example 1 complete.\n");
    printf("  Key takeaway: ETH (1999) -> SETH (2009) -> Fine-grained (2010+)\n");
    printf("  ETH implies FPT != W[1] and no 2^{o(n)} for 3SAT.\n");
    printf("==============================================================\n");

    return 0;
}
