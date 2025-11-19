#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/time.h>
#include <papi.h>

#define N 2048

__attribute__((aligned(64))) static uint32_t a[N];
__attribute__((aligned(64))) static uint32_t c[N];
volatile uint32_t sink = 0;

void l1_kernel(size_t iters) {
    for (size_t t = 0; t < iters; ++t) {
        uint32_t tt = (uint32_t)(t + 1);
        uint32_t *pa = a;
        uint32_t *pc = c;
        size_t n = N;

        __asm__ __volatile__ (
            "xor %%rax, %%rax\n\t"
            "1:\n\t"
            "mov    (%[pa], %%rax, 4), %%r8d\n\t"
            "mov    (%[pc], %%rax, 4), %%r9d\n\t"
            "add    %[tt], %%r8d\n\t"
            "add    %%r9d, %%r8d\n\t"
            "mov    %%r8d, (%[pc], %%rax, 4)\n\t"
            "inc    %%rax\n\t"
            "cmp    %[n], %%rax\n\t"
            "jb     1b\n\t"
            :
            : [pa]"r"(pa),
              [pc]"r"(pc),
              [n]"r"(n),
              [tt]"r"(tt)
            : "rax", "r8", "r9", "memory"
        );
    }
    sink = c[N / 2];
}

double now_sec() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (double)tv.tv_sec + (double)tv.tv_usec * 1e-6;
}

int main() {
    for (size_t i = 0; i < N; ++i) {
        a[i] = (uint32_t)i;
        c[i] = 1;
    }

    l1_kernel(1000);

    int retval = PAPI_library_init(PAPI_VER_CURRENT);
    if (retval != PAPI_VER_CURRENT) {
        printf("PAPI init error: %d\n", retval);
        return 1;
    }

    int events[2] = { PAPI_TOT_CYC, PAPI_L1_DCM };
    long long values[2] = {0, 0};
    int event_set = PAPI_NULL;

    retval = PAPI_create_eventset(&event_set);
    if (retval != PAPI_OK) {
        printf("PAPI_create_eventset error: %d\n", retval);
        return 1;
    }

    retval = PAPI_add_events(event_set, events, 2);
    if (retval != PAPI_OK) {
        printf("PAPI_add_events error: %d\n", retval);
        return 1;
    }

    const size_t ITERS = 20000;

    double t0 = now_sec();
    retval = PAPI_start(event_set);
    if (retval != PAPI_OK) {
        printf("PAPI_start error: %d\n", retval);
        return 1;
    }

    l1_kernel(ITERS);

    retval = PAPI_stop(event_set, values);
    if (retval != PAPI_OK) {
        printf("PAPI_stop error: %d\n", retval);
        return 1;
    }
    double t1 = now_sec();

    double seconds = t1 - t0;

    long long tot_cyc = values[0];
    long long l1_dcm  = values[1];

    double bytes_model = 3.0 * 4.0 * (double)N * (double)ITERS;
    double bw_model = bytes_model / seconds / (1024.0 * 1024.0 * 1024.0);
    double b_per_cycle = bytes_model / (double)tot_cyc;

    double sum = 0.0;
    for (size_t i = 0; i < N; ++i) {
        sum += c[i];
    }

    printf("Time: %.6f s\n", seconds);
    printf("BW model (2R1W, 4B): %.3f GB/s\n", bw_model);
    printf("Bytes per cycle (model): %.3f B/cycle\n", b_per_cycle);
    printf("PAPI_TOT_CYC: %lld\n", tot_cyc);
    printf("PAPI_L1_DCM: %lld\n", l1_dcm);
    printf("Checksum: %.6f, sink=%u\n", sum, sink);

    return 0;
}

