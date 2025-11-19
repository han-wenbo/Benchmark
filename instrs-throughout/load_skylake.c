#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <papi.h>

#define IDX_CYCS 1
#define IDX_DCL1_MISS 0


/* <This microbench can measure the number of load units of Skylake>.
 **
 * We have a working set which is composed of three arraies a, b c. 
 *
 * 458 has three meanings: 
 *   1) each array has 458 elements of int;
 *   2) our kernel is UNROLLED a factor of 458. 
 *      In each of the 458 unrolled iterations, 
 *      the kernel loads from arrays a, b and c.
 *   3) as the uop-cache Skylake is 1536, and mov 
 *      instrcution used for load, it will be
 *      decoded into one uop,
 *
 * There will be variable @blocks, which is the number of times that
 * the 458 operations need to be executed.
 *
 * Hence, we define a variable N = blocks * 458 blow to represents 
 * the total iter rations number of the kernel.
 *
 * Hence, the size in bytes of the working set is N * 3 * sizeof(int).
 *
 **/
extern void kernel_458(int *a, int *b, int *c, int d);

int main(void)
{
    const long blocks = 2;            

    int retval;

    /* The total iterations number. */
    const long N   = blocks * 458;
    /* the total loads number of our kernel */
    const long LDN = N * 3; 

    int *a = aligned_alloc(64, N * sizeof(int));
    int *b = aligned_alloc(64, N * sizeof(int));
    int *c = aligned_alloc(64, N * sizeof(int));

    if (!a || !b || !c) {
        perror("alloc");
        return 1;
    }

    for (size_t i = 0; i < N; ++i) {
        a[i] = (int)i;
        b[i] = (int)(2 * i);
    }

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

    
    if (PAPI_add_event(EventSet, PAPI_L1_DCM) != PAPI_OK) {
        fprintf(stderr, "Failed to add PAPI_TOT_CYC\n");
        return 1;
    }

    if (PAPI_add_event(EventSet, PAPI_TOT_CYC) != PAPI_OK) {
        fprintf(stderr, "Failed to add PAPI_TOT_CYC\n");
        return 1;
    }
/* 
 * Measure the overheads of PAPI
 **
 * If we coment these two lines code and the set const ITERS = 1, the part of
 * measurement will cost about 4000 cycles. However, if we keep these
 * two lines, that part just costs 2000 cycles, because this is a kind
 * of warm-up!!
 *
 * Another interesting phnomonen is that: 
 *   1) if we iterate these two lines code many times, running them 
 *      again will only cost 200 cycles each time. 
 *   2) however, the fisrt time it runs, it will require 2000 cycles.
 **/
   
    PAPI_start(EventSet);
    PAPI_stop(EventSet, values);
    
    printf("PAPI empty region cycles = %lld\n", values[IDX_CYCS]);
    printf("PAPI empty region L1_DCM = %lld\n", values[IDX_DCL1_MISS]);

    /* warm up part*/
    for(int i = 0; i < 1000; i++) 
      kernel_458(a,b,c,blocks);


/* The part of measurment.
 ** 
 * The const ITERS and the loop below is amorize the overheads of PAPI.
 * If we do not loop here, the results is interesting and not accurate:
 * although we warm up, the cache miss rate is high(WHY?), and PAPI c-
 * osts about 2000 cycles, whereas PAPI and one iteration just cost 4-
 * 000 cycles.
 *
 **/

#define ITERS 100
    PAPI_start(EventSet);

    for(int i = 0; i < ITERS; i++) 
      kernel_458(a,b,c,blocks);

    PAPI_stop(EventSet, values);
/* The part of measurment ends*/    


    printf("Cycs:%llu \n", values[1]); 
    printf("TOTAL_LOAD:%u \n",LDN * ITERS);
    printf("Load uints number:%f \n", (double) ( ITERS * LDN / (double) (values[IDX_CYCS]))); 
    printf("Cache miss percentage:%f \n",  (double) (values[IDX_DCL1_MISS]) / (double) (ITERS * LDN)); 
 

    long long sum = 0;
    for (size_t i = 0; i < N; ++i)
        sum += c[i] + a[i];

    printf("sum = %lld\n", sum);

    free(a);
    free(b);
    free(c);
    return 0;
}

