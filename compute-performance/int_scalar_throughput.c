#include <stdio.h>
#include <stdint.h>
#include <time.h>

static double diff_sec(struct timespec a, struct timespec b) {
    return (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9;
}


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


int main() {
    const long long iters = 50000000000LL;
    int sink;

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    sink = int_alu_loop(iters);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double seconds = diff_sec(t0, t1);

    printf("sink = %u\n", sink);

    const double ops_per_iter = 64.0;
    double total_ops = ops_per_iter * iters;  
    double gops = total_ops / seconds / 1e9;  

    printf("Time = %.6f s\n", seconds);
    printf("ALU ops = %.0f\n", total_ops);
    printf("Throughput = %.6f G int-ops/s\n", gops);

    return 0;
}

