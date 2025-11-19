#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/time.h>
#include <time.h>
#include <papi.h>


typedef  uint64_t TYPE;
#define  MIN_SIZE (2 * 1024)             // 2KiB working set
#define  MAX_SIZE (64 * 1024 * 1024)     // 32MiB 
#define  FACTOR 2
#define  LEN  (MAX_SIZE / sizeof(TYPE) / 2)  
__attribute__((aligned(64))) static TYPE a[LEN];
__attribute__((aligned(64))) static TYPE c[LEN];
TYPE sink = 0;

void kernel(size_t iters, size_t working_set_elements_num, TYPE tt) {
    for (size_t t = 0; t < iters; ++t) {
        TYPE *pa = a;
        TYPE *pc = c;
        size_t n = working_set_elements_num;

        __asm__ __volatile__ (
            "xor %%rax, %%rax\n\t"
            "1:\n\t"
            "mov    (%[pa], %%rax, 8), %%r8d\n\t"
            "mov    (%[pc], %%rax, 8), %%r9d\n\t"
            "add    %[tt], %%r8\n\t"
            "add    %%r9, %%r8\n\t"
            "mov    %%r8, (%[pc], %%rax, 4)\n\t"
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

   /* Why if I comment this, running time will increase??? */
   sink = c[198];
}

static double diff_sec(struct timespec a, struct timespec b) {
    return (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9;
}



int main() {
    size_t working_set = MIN_SIZE;

    for (size_t i = 0; i < LEN; ++i) {
        a[i] = (TYPE)i;
        c[i] = 1;
    }


    printf("# %-8s %-8s %-10s %-8s %-8s %-16s %-16s\n",
            "working_set",
            "moved_MB",
           "time_s", "GBps"
            "GOPs", "AI_FLOP_per_Byte"
           );

    while(working_set <= MAX_SIZE) {

        struct timespec t0, t1;
        size_t current_elems = working_set / sizeof(TYPE) / 2; // because we have two array, which ___ the working set.
        size_t ITERS = 10000;
        // warm up
        kernel(500, current_elems, 18);

        clock_gettime(CLOCK_MONOTONIC, &t0);
        kernel(ITERS, current_elems, 18);
        clock_gettime(CLOCK_MONOTONIC, &t1);
       
        double seconds = diff_sec(t0,t1);  

         
        size_t total_data_moved = ITERS * current_elems * sizeof(TYPE)  * 3;

        double gbps        = (total_data_moved / 1e9) / seconds;

        double total_siop = ITERS * current_elems * 3;
        double total_ld   = ITERS * current_elems * 3;
        double gsiops     = total_siop / (seconds * 1e9);
        double ai         = total_ld / total_data_moved; 
        printf("%8.2f  %10.2f %10.3f  %8.3f %13.3e %8.3f \n",
               (double)working_set / 1024,
               (double)total_data_moved / (1000 * 1000),
               seconds,
               gbps,
               gsiops,
               ai);


        //printf("Time: %.6f s\n", seconds);
        //printf("BW model (2R1W, 4B): %.3f GB/s\n", throughput_gbs);


        working_set *= FACTOR;
    }
/*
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

    l1_kernel(1000);
    const size_t ITERS = 20000;

    struct timespec t0, t1;
    retval = PAPI_start(event_set);
    if (retval != PAPI_OK) {
        printf("PAPI_start error: %d\n", retval);
        return 1;
    }
    clock_gettime(CLOCK_MONOTONIC, &t0);

    l1_kernel(ITERS);

    clock_gettime(CLOCK_MONOTONIC, &t1);
    retval = PAPI_stop(event_set, values);
    if (retval != PAPI_OK) {
        printf("PAPI_stop error: %d\n", retval);
        return 1;
    }
    double seconds = diff_sec(t0, t1);

    long long tot_cyc = values[0];
    long long l1_dcm  = values[1];

    double bytes_model = 3.0 * 4.0 * (double)N * (double)ITERS;
    double bw_model = bytes_model / seconds / (1000 * 1000 * 1000);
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
*/
    return 0;
}

