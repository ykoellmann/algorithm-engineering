# Lecture 07 – Guided Vectorization and Intrinsics Data Types

## Task 1: Three Clauses of #pragma omp simd

Code: [`task1/reduction.cpp`](task1/reduction.cpp), [`task1/aligned.cpp`](task1/aligned.cpp)

reduction(+ : result): In a sum every iteration needs the result of the previous one. A compiler is not allowed to vectorize this loop on its own, because a vector register adds several partial sums in parallel and floating-point addition is not associative, so the result could change in the last digits. The reduction clause gives the permission. Every vector lane gets its own partial sum, and they are added up at the end. Without the clause the compiler needs -ffast-math for the same permission.

aligned(a, b : 64): It promises that the pointers are aligned to 64 bytes, so the compiler can use aligned loads and stores and does not need extra code for the first elements. The promise is not checked. If the data is not aligned, the program can crash, because the compiler relies on it. This is why the lecture uses the aligned_vector with a 64-byte allocator and a.data().

safelen(k): It is needed for correctness, not for speed. If an iteration depends on an iteration that lies k or more steps back, for example a[i + 8] = a[i] * 2, then a vector can hold up to 8 elements without breaking the dependency, so safelen(8) is correct. A larger value gives wrong results, which is the difference to simdlen, which is only a preference of the programmer for the vector length and cannot change the result (not measured).

Run: g++ FLAGS -fopenmp reduction.cpp && ./a.out (same for aligned.cpp)

Results for 500,000,000 doubles (reduction.cpp), compiled with GCC 16.2.1 on an AMD Ryzen 9 7900, three runs:

| Flags | sum | sum with reduction clause |
|---|---|---|
| -O3 -march=native | 0.41 s | 0.075 – 0.083 s |
| -O3 -march=native -ffast-math | 0.077 – 0.078 s | 0.075 – 0.077 s |

Without -ffast-math the clause makes the sum about 5 times faster. With -ffast-math GCC vectorizes the plain loop by itself and both are equally fast. 500,000,000 doubles are 4 GB, so 0.077 s are about 52 GB/s, which is probably the memory bandwidth (not measured).

Results for aligned.cpp (n = 1000 floats, 10,000,000 repetitions), -O3 -march=native, with and without the aligned clause on the same 64-byte aligned data: 0.199 – 0.200 s in both cases, also with -ffast-math. So I could not see an effect of the clause on this CPU. Probably modern CPUs load unaligned and aligned addresses equally fast (not checked in the assembly). In the lecture the clause gave a small speedup, but that was a different machine.

## Task 2: AVX-512 Data Types

![AVX-512 data types](task2/avx512_data_types.png)

## Task 3: Intel MMX for Multimedia PCs

I chose the hiding of MMX in the floating-point registers and the saturating arithmetic.

### MMX inside the floating-point registers
MMX needed 64-bit registers, but the authors could not add new state to the processor. Operating systems save the registers of a task when they switch tasks, and an operating system that does not know about new registers would not save them. So the eight MMX registers MM0 – MM7 are the lower 64 bits of the eight floating-point registers. The OS already saves them, and every existing operating system, for example Windows 95, worked without a change. When an MMX instruction writes a register, the exponent and sign bits are set to ones, so the value looks like a NaN as a float and cannot be mistaken for a real floating-point number. The price is that one routine should not use MMX and floating-point at the same time, and the programmer has to reset the floating-point state with the EMMS instruction after the MMX code. I find this interesting because the design of the instruction set was decided by backward compatibility and not by what would be best for the hardware. A similar idea is still used today: the lower 128 bits of an AVX2 register can be used as an SSE register, so old SSE code still runs.

### Saturating arithmetic
With normal (wrap-around) arithmetic a result that is too large loses its highest bit. The paper gives the example F000h + 3000h = 12000h, which does not fit into 16 bits and becomes 2000h, smaller than both inputs. With saturating arithmetic the result stays at the largest value, here FFFFh. For pixels this is what we want: two bright pixels added together should stay white and not become dark, and when a polygon is shaded towards black, a value must not wrap around to white (the paper's Gouraud shading example). The paper also uses it for the difference of two frames of a video, with two unsigned saturating subtractions (A − B and B − A) that are combined with an OR. One of the two results is always 0, because negative values are cut to 0, so the OR gives the absolute difference of 8 pixels at once. I find this interesting because saturation does in one instruction what would need a compare and a branch for every single pixel in scalar code.
