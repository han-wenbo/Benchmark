#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <papi.h>




/* Iterate @d * 256 times and during each iteration, issue two 4-bytes loads and one 4-bytes store */
void kernel_256(int *a, int *b, int *c, int d);

static __inline__ unsigned long long rdtsc(void) {
    unsigned hi, lo;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((unsigned long long)lo) | (((unsigned long long)hi) << 32);
}


int main(void)
{
    const long blocks = 8;            

    int retval;
    /* The uop-cahce of sky can accommdate 256 * 4 uop. */
    const long N = blocks * 256;

    /* The size of working set is N * 3 * sizeof(int). about 500KB */
    int *a = aligned_alloc(64, N * sizeof(int));
    int *b = aligned_alloc(64, N * sizeof(int));
    int *c = aligned_alloc(64, N * sizeof(int));

    if (!a || !b || !c) {
        perror("alloc");
        return 1;
    }
/*
    for (size_t i = 0; i < N; ++i) {
        a[i] = (int)i;
        b[i] = (int)(2 * i);
    }
*/
    /* warm up */
    int EventSet = PAPI_NULL;
    unsigned long long values[2];

    retval = PAPI_library_init(PAPI_VER_CURRENT);
    if (retval != PAPI_VER_CURRENT) {
        fprintf(stderr, "PAPI init error\n");
        return 1;
    }

    if (PAPI_create_eventset(&EventSet) != PAPI_OK) {
        fprintf(stderr, "Failed to create event set\n");
        return 1;
    }

    
    //if (PAPI_add_event(EventSet, PAPI_TOT_CYC) != PAPI_OK) {
    if (PAPI_add_event(EventSet, PAPI_L1_DCM) != PAPI_OK) {
        fprintf(stderr, "Failed to add PAPI_TOT_CYC\n");
        return 1;
    }
    if (PAPI_add_event(EventSet, PAPI_TOT_CYC) != PAPI_OK) {
        fprintf(stderr, "Failed to add PAPI_TOT_CYC\n");
        return 1;
    }

//    Do not need to warm up, beacuse
    kernel_256(a,b,c,blocks);
    kernel_256(a,b,c,blocks);
    kernel_256(a,b,c,blocks);
    kernel_256(a,b,c,blocks);
    kernel_256(a,b,c,blocks);


#define ITERS 1
    PAPI_start(EventSet);
    /* As i increases, the number of store per cycle will converge to the number of store units. WHY? */
    for(int i = 0; i < ITERS; i++) 
      kernel_256(a,b,c,blocks);
    PAPI_stop(EventSet, values);


    printf("Cyc_papi:%llu \n", values[1]); 
    printf("Store uints number:%f \n", (double) (ITERS * (N*3)/ (double) values[1])); 

    printf("cache miss percentage:%f \n",  (double) values[0] * 16 / (double) (ITERS * (N*3))); 
    // 简单检查一下结果
    long long sum = 0;
    for (size_t i = 0; i < N; ++i)
        sum += c[i];

    printf("sum = %lld\n", sum);

    free(a);
    free(b);
    free(c);
    return 0;
}

