// file: load_store_skylake.c
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>


static inline unsigned long long rdpmc(void)
{
    unsigned int lo, hi;
    unsigned int ecx = (1u << 30) | 1u;

    asm volatile("rdpmc" : "=a"(lo), "=d"(hi) : "c"(ecx));
    return ((unsigned long long)hi << 32) | lo;
}


/* Iterate @d * 384 times and during each iteration, issue two 4-bytes loads and one 4-bytes store */
void kernel_384(int *a, int *b, int *c, int d);

static __inline__ unsigned long long rdtsc(void) {
    unsigned hi, lo;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((unsigned long long)lo) | (((unsigned long long)hi) << 32);
}


int main(void)
{
    const long blocks = 128;            

    /* The uop-cahce of sky can accommdate 384 * 4 uop. */
    const long N = blocks * 384;

    /* The size of working set is N * 3 * sizeof(int). about 500KB */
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

    /* warm up */
    kernel_384(a,b,c,blocks);
    kernel_384(a,b,c,blocks);
    kernel_384(a,b,c,blocks);
    kernel_384(a,b,c,blocks);
    kernel_384(a,b,c,blocks);

   
    unsigned long long t00 = rdtsc();
    unsigned long long t0 = rdpmc();
    kernel_384(a,b,c,blocks);
    unsigned long long t0 = rdpmc();
    unsigned long long t11 = rdtsc() - t00;  

    printf("rdpmc: %llu \n" t11)
    printf("Cyc:%llu \n", t1); 
    printf("ldnum:%f \n", (double) (N*3)/ (double) t1); 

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

