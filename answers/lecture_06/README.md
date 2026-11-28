# Lecture 06 – Auto Vectorization

## Task 1: SSE, AVX(2) and AVX-512

SSE has 128-bit vectors and 16 registers (`xmm0` – `xmm15`). It exists since 1999 and was the first set with float support, the older MMX (1997) only had integers. One register holds four 32-bit floats. Without flags like `-march=native` compilers use SSE(2), because nearly every x86 CPU has it. This is why SSE2 code is so portable, it even runs on ARM machines (not natively, but through translation).

AVX and AVX2 have 256-bit vectors and also 16 registers (`ymm0` – `ymm15`), launched in 2011 and 2013. One register holds eight 32-bit floats. Each new set also brought new instructions, for example permutations or horizontal operations inside one vector (like summing up all elements). Most Intel mainstream CPUs support AVX2, which is why it is the main set in this lecture.

AVX-512 has 512-bit vectors and 32 registers (`zmm0` – `zmm31`), launched in 2017. One register holds sixteen 32-bit floats. It is mainly on high-performance and server CPUs, and code compiled for it only runs on CPUs that have it. The sets are backward compatible, so AVX2 code also runs on an AVX-512 CPU. It could even be a bit faster there, because there are 32 `ymm` registers instead of 16 (not measured). In assembly the register names show which set is used, but only as a strong hint.

The optional article about SIMD intrinsics is not read yet.

**Sources:**
- Lecture 06 slides 3–4 and lecture video (parts 03 and 04)

## Task 2: Memory Aliasing and Performance

Code: [`task2/pointer_aliasing.cpp`](task2/pointer_aliasing.cpp) (original from the lecture, only `noinline` added to the three functions)

If two pointers may point to the same memory, the compiler can only do optimizations that are also correct in this case. In `sum_all` the pointer `dest` could point into `arr`, so every write to `*dest` could change a later `arr[i]`. Because of this the loop is not vectorized (checked with `-fopt-info-vec`). Two ways to avoid it:

- `__restrict__` on `arr` and `dest`, which promises that the memory does not overlap (`sum_all_not_aliased`)
- a local variable for the sum, written to `*dest` once at the end (`sum_all_not_aliased2`, not measured)

Run: `g++ <flags> -fopenmp pointer_aliasing.cpp && ./a.out`

Results for 100,000,000 calls with n = 96 ints, compiled with GCC 16.2.1 on an AMD Ryzen 9 7900:

| Flags | possible aliasing | `__restrict__` |
|---|---|---|
| `-O2` | 3.35 s | 2.94 s |
| `-O3` | 3.44 s | 0.82 s |
| `-O3 -march=native` | 3.20 s | 0.22 s |
| `-Ofast -march=native -ffast-math` | 3.17 s | 0.23 s |

With `-O2` GCC does not vectorize any of the loops, so there is almost no difference. From `-O3` on only the `__restrict__` version is vectorized, and with `-march=native` (AVX-512) it is about 14 times faster.

Without `noinline` both versions need 0.17 – 0.18 s with `-Ofast`. They are probably inlined into `main`, where the compiler can see that the pointers do not overlap (not checked in the assembly).

**Sources:**
- Lecture 06 slides 10–11 and lecture video (parts 09 and 10)

## Task 3: Unit Stride vs. Larger Strides

Code: [`task3/strided_access.cpp`](task3/strided_access.cpp) (unchanged from the lecture)

- With stride 1 the elements for one vector register lie next to each other, so one load instruction is enough.
- With stride 8 the elements are spread out and would have to be collected with gather instructions, which are slow.
- Memory is read in cache lines of 64 bytes (eight doubles). With stride 8 only one double per line is used and seven are thrown away, so most of the memory bandwidth and cache is wasted.
- Stride-1 loops are also much easier for the compiler to vectorize.

Run: `g++ -Ofast -march=native -ffast-math -fopenmp strided_access.cpp && ./a.out`

Results for n = 500,000,000 doubles, compiled with GCC 16.2.1 on an AMD Ryzen 9 7900, three runs:

| Function | Time |
|---|---|
| `sum1` (stride 8) | 0.134 – 0.135 s |
| `sum2` (stride 1) | 0.083 – 0.088 s |

Both functions load every cache line, so they read the same amount from RAM. But `sum2` adds eight times more elements and is still about 1.6 times faster. `-fopt-info-vec` says only `sum2` is vectorized, so this is probably the reason (not measured separately).

**Sources:**
- Lecture 06 slides 12–13 and lecture video (part 11)

## Task 4: Structure of Arrays

Code: [`task4/soa_vs_aos.cpp`](task4/soa_vs_aos.cpp) (unchanged from the lecture)

I would prefer a Structure of Arrays when a computation runs over one field of all records, for example min, max, sum or average of all `x` values. The values lie one after another in memory, which gives stride-1 access, easier vectorization and full use of the cache lines. Column stores in databases work like this.

It is worse when the code needs all fields of one record together. In a SoA the record is spread over several arrays and the locality is lost, so an Array of Structures is better. A mix of both is the Array of Structures of Arrays (AoSoA) with small SoA blocks, for example eight records.

Run: `g++ -Ofast -march=native -ffast-math -fopenmp soa_vs_aos.cpp && ./a.out`

Results for the squared distance of 512 pairs of 3D float points, repeated 10,000,000 times, compiled with GCC 16.2.1 on an AMD Ryzen 9 7900, three runs:

| Layout | Time |
|---|---|
| Array of Structures | 2.00 – 2.01 s |
| Structure of Arrays | 0.60 s |

SoA is about 3.3 times faster. GCC vectorizes both loops, so it is not only vectorization. In the AoS version `x`, `y` and `z` are interleaved and probably have to be sorted into separate registers first (not checked in the assembly). The arrays are small and stay in the cache, so this shows the effect on the instructions and not on the memory bandwidth.

**Sources:**
- Lecture 06 slides 14–16 and lecture video (parts 12 to 14)
