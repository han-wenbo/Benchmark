

#### Test the load instrction throughput or the number of load units:
```
cd ./instrs-throughout
python3 gen_load_kernel.py
gcc -O0 -march=native  -fno-tree-vectorize load_skylake.c kernel_458.S -lpapi -o test
./test
```
