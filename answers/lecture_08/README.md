# Lecture 08 – Vector Intrinsics and Instruction-Level Parallelism

## Task 1: 8 × 8 Matrix Transposition

Code: [`task1/transposition8x8.cpp`](task1/transposition8x8.cpp), [`task1/transpose_large.cpp`](task1/transpose_large.cpp)

The naive version swaps a[i][j] and a[j][i] for 28 pairs with scalar loads and stores. The intrinsics version keeps the 8 rows in 8 AVX2 registers (one __m256 with 8 floats per row) and uses only shuffles in three steps:

- unpacklo/unpackhi (8 instructions) interleave the elements of two neighboring rows
- shuffle_ps and blend_ps (4 + 8 instructions) combine the 64-bit pairs
- permute2f128 (8 instructions) swaps the 128-bit halves

The third step is needed because unpack and shuffle work inside each 128-bit half of the register separately. For a = 0..7 and b = 10..17, _mm256_unpacklo_ps(a, b) gives 0 10 1 11 4 14 5 15, so the elements of the upper half never get into the lower half. Only the permute can cross this border. The unpack instructions come from MMX: the paper from lecture 7 transposes a matrix with punpckldq and punpckhdq (Figure 7). The slide says that this small transposition is the building block for larger matrices, so I tested that.

Run: g++ -O2 -march=native -fopenmp transposition8x8.cpp && ./a.out

Results for 100,000,000 transpositions of one 8 × 8 matrix, compiled with GCC 16.2.1 on an AMD Ryzen 9 7900, three runs:

| Version | Time | per matrix |
|---|---|---|
| naive | 1.54 s | 15.4 ns |
| intrinsics | 0.394 – 0.396 s | 3.9 ns |

The intrinsics version is about 3.9 times faster, the slide says 5 times (other machine and compiler, not checked). With -O3 or -Ofast the self-check of the program prints "failed!". With -fno-strict-aliasing it does not, so probably the compiler uses that the code reads a float array through an int pointer (undefined behavior), but I did not check the assembly. I used -O2.

### Larger matrices

transpose_large.cpp transposes a float matrix of size n × n out of place (b = a^T) in three ways: the naive double loop, the same loop in tiles of bs × bs elements (cache blocking), and the same tiles where the inner work is done with the 8 × 8 AVX2 kernel (the kernel from the lecture, but loading and storing with row length n). All results were compared with the naive version. The best of 7 runs is shown, the best tile size is bold.

Run: g++ -O2 -march=native -fopenmp transpose_large.cpp && ./a.out

| n | naive | tiles, scalar (bs = 8 / 32 / 64 / 128) | tiles, AVX2 kernel (bs = 8 / 32 / 64 / 128) |
|---|---|---|---|
| 512 | 0.59 ms | 0.25 / 0.29 / 0.28 / 0.68 ms | 0.075 / 0.059 / **0.054** / 0.084 ms |
| 4096 | 168 ms | 69 / **64** / 78 / 166 ms | 24 / **14** / 16 / 21 ms |
| 16384 | 3360 ms | **1620** / 2300 / 2750 / 3465 ms | 417 / **294** / 319 / 388 ms |

- The naive loop is slow for large n, because it reads one row but writes one column, so every write goes to a different cache line. Tiling alone gives about 2 – 2.6 times (n = 4096 and 16384).
- The AVX2 kernel on top gives another 4.5 times for n = 4096 and 5.5 times for n = 16384 compared to the best scalar tiling, and about 12 times compared to the naive version. So the vector kernel and the cache blocking add up, and neither of them alone is enough.
- The best tile size changes with n (64 for n = 512, 32 for n = 4096), and with 128 the scalar tiling is no better than the naive loop. I did not find out why, probably the tile does not fit into the L1 cache any more or the rows of a tile compete for the same cache sets (not measured).

## Task 2: Latency and Throughput

Code: [`task2/latency_throughput.cpp`](task2/latency_throughput.cpp)

Latency tells how long one intrinsic needs until its result can be used. Throughput tells how often a new one of the same kind can be started. For _mm256_fmadd_ps the Intrinsics Guide lists on Skylake a latency of 4 and a throughput of 0.5 cycles per instruction. So each fmadd needs 4 cycles, but a new one can start every half cycle. The two numbers matter in different situations: latency when the next instruction needs the result (like the accumulator of a sum, where every addition waits for the previous one), throughput when the instructions are independent. To reach the throughput, about latency / throughput independent instructions must be in flight at the same time. This is the reason why loop unrolling with several accumulators helps.

To check this, the program runs K independent chains of _mm256_fmadd_ps. Each fmadd uses the result of the previous fmadd of its own chain.

Run: g++ -O2 -march=native -fopenmp latency_throughput.cpp && ./a.out

Results for 200,000,000 iterations, compiled with GCC 16.2.1 on an AMD Ryzen 9 7900, three runs (the values differ by less than 1 %):

| Independent chains | Time per fmadd | Speedup |
|---|---|---|
| 1 | 1.095 ns | 1.0× |
| 2 | 0.548 ns | 2.0× |
| 4 | 0.274 ns | 4.0× |
| 8 | 0.137 ns | 8.0× |
| 12 | 0.137 ns | 8.0× |
| 16 | 0.137 ns | 8.0× |

With one chain the speed is given by the latency. Every additional chain fills the gaps, until 8 chains are enough and more chains do not help. So the latency is 8 times the throughput time. I did not convert the times into cycles, because I did not fix the clock speed. If the latency is 4 cycles as on Skylake (not checked), the CPU starts 2 fmadd per cycle, as on the slide.

## Task 3: Analyzing Vectorized Hash Tables Across CPU Architectures

I chose that naive vectorization does not work and that the results differ between CPU architectures.

### Naive vectorization is not enough
The paper compares three vectorized hashing schemes. Vectorized linear probing (VLP) is the direct idea: load several neighboring keys into one register and compare them with the search key at once. It does not perform well. With 128-bit registers and 64-bit keys only two keys fit into a register, which is too little parallelism to pay for the extra work. The better schemes change the data layout. Vectorized fingerprinting (VFP) compares 8- or 16-bit hashes of the keys, so many more elements fit into one register, and only on a match the real key is checked. Bucket-based comparison (BBC) puts the fingerprints and the key-value pairs of a bucket together, with as many fingerprints per bucket as fit into the register. A flag in the bucket says if it has overflowed, so a lookup can stop early. BBC is more than 2 times faster than scalar linear probing, and 1.4 to 3 times faster than the best scalar scheme (Robin Hood) at high load factors. I find this interesting because it fits the lecture: vectorizing a loop does not help if the data layout does not fit, like in the Structure of Arrays task in lecture 6. Here the hash table itself had to be redesigned.

### Results differ between architectures
The paper implements the schemes on Intel and AMD x86, ARM and Power with six vector instruction sets. The speedup from vectorization differs between them. The Power machine has registers that are four times smaller than the Intel machine (128 bit instead of 512 bit), but it gets the same relative speedup for VFP and BBC. The authors point out that an evaluation with 128-bit registers on x86 alone would lead to the conclusion not to vectorize, and one on Power to the opposite. Also the largest register is not always the best one, for low load factors SSE is faster than AVX-512. There are differences in single instructions too: a movemask (collecting one bit per element) exists on x86, but is expensive on Power, and some instructions on the ARM A64FX have a high latency and low throughput. The authors' abstraction layer over all instruction sets needs more than 2000 lines of code. I find this interesting because it shows the point of lecture 7 with a real example: code with intrinsics is not portable, and the performance is not portable either, so every platform has to be measured and tuned separately.
