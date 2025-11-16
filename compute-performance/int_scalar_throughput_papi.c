#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <sched.h>
#include <unistd.h>
#include <papi.h>

#define ALU_PER_ITER 64

__attribute__((noinline))
static int int_alu_loop(long long iters)
{
    int x0 = 1, x1 = 2, x2 = 3, x3 = 4;
    int x4 = 5, x5 = 6, x6 = 7, x7 = 8;

    for (long long i = 0; i < iters; i++) {
        asm volatile(
            "addl $1, %0\n\t"
            "addl $1, %0\n\t"
            "addl $1, %0\n\t"
            "addl $1, %0\n\t"

            "addl $1, %1\n\t"
            "addl $1, %1\n\t"
            "addl $1, %1\n\t"
            "addl $1, %1\n\t"

            "addl $1, %2\n\t"
            "addl $1, %2\n\t"
            "addl $1, %2\n\t"
            "addl $1, %2\n\t"

            "addl $1, %3\n\t"
            "addl $1, %3\n\t"
            "addl $1, %3\n\t"
            "addl $1, %3\n\t"

            "addl $1, %4\n\t"
            "addl $1, %4\n\t"
            "addl $1, %4\n\t"
            "addl $1, %4\n\t"

            "addl $1, %5\n\t"
            "addl $1, %5\n\t"
            "addl $1, %5\n\t"
            "addl $1, %5\n\t"

            "addl $1, %6\n\t"
            "addl $1, %6\n\t"
            "addl $1, %6\n\t"
            "addl $1, %6\n\t"

            "addl $1, %7\n\t"
            "addl $1, %7\n\t"
            "addl $1, %7\n\t"
            "addl $1, %7\n\t"

            "addl $1, %0\n\t"
            "addl $1, %0\n\t"
            "addl $1, %0\n\t"
            "addl $1, %0\n\t"

            "addl $1, %1\n\t"
            "addl $1, %1\n\t"
            "addl $1, %1\n\t"
            "addl $1, %1\n\t"

            "addl $1, %2\n\t"
            "addl $1, %2\n\t"
            "addl $1, %2\n\t"
            "addl $1, %2\n\t"

            "addl $1, %3\n\t"
            "addl $1, %3\n\t"
            "addl $1, %3\n\t"
            "addl $1, %3\n\t"

            "addl $1, %4\n\t"
            "addl $1, %4\n\t"
            "addl $1, %4\n\t"
            "addl $1, %4\n\t"

            "addl $1, %5\n\t"
            "addl $1, %5\n\t"
            "addl $1, %5\n\t"
            "addl $1, %5\n\t"

            "addl $1, %6\n\t"
            "addl $1, %6\n\t"
            "addl $1, %6\n\t"
            "addl $1, %6\n\t"

            "addl $1, %7\n\t"
            "addl $1, %7\n\t"
            "addl $1, %7\n\t"
            "addl $1, %7\n\t"

            : "+r"(x0), "+r"(x1), "+r"(x2), "+r"(x3),
              "+r"(x4), "+r"(x5), "+r"(x6), "+r"(x7)
            :
            : "cc"
        );
    }

    volatile int sink = x0 + x1 + x2 + x3 + x4 + x5 + x6 + x7;
    (void)sink;
    return sink;
}

static double diff_sec(struct timespec a, struct timespec b)
{
    return (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9;
}

int main(int argc, char **argv)
{
    long long iters = 5000000000LL; 

    printf("Iterations: %lld, ALU ops per iter: %d\n", iters, ALU_PER_ITER);

    struct timespec l0, l1;
    long long loop_cycles = 0;
    int EventSet = PAPI_NULL;
    int have_papi = 0;
    if (PAPI_library_init(PAPI_VER_CURRENT) != PAPI_VER_CURRENT) {
        fprintf(stderr, "PAPI init error, continue without it.\n");
    }

    if (PAPI_create_eventset(&EventSet) == PAPI_OK &&
        PAPI_add_event(EventSet, PAPI_TOT_CYC) == PAPI_OK) {
        have_papi = 1;
    }


    long long cycles = 0;
    volatile int sink;
    if (have_papi) PAPI_start(EventSet);
    sink = int_alu_loop(iters);
    if (have_papi) PAPI_stop(EventSet, &cycles);

    double total_alu_ops = (double)ALU_PER_ITER * (double)iters;

    printf("sink:%d\n", sink);
    printf("Total INT ALU ops: %.0f\n", total_alu_ops);

    if (have_papi) {
        double cyc = (double)cycles - loop_cycles;
        double ops_per_cyc = total_alu_ops / cyc;
        printf("PAPI_TOT_CYC: %.0f\n", cyc);
        printf("INT ALU ops per cycle: %.6f\n", ops_per_cyc);
    }
    else {
       asser(0);
    }

    return 0;
}

