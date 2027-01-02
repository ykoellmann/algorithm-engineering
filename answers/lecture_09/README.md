# Lecture 09 – Cache and Main Memory

## Task 1: Bandwidth-Bound vs. Compute-Bound

In a compute-bound computation the bottleneck is the CPU. The data is small or is used so often that it is always in a register or in the cache, and the time is spent on arithmetic. The example from the lecture is the estimation of pi by numerical integration: every iteration does a few multiplications and one division on values that only depend on the loop counter, and it reads no array from memory. In a bandwidth-bound computation the bottleneck is the memory access. The example is the sum of all elements of a big matrix in RAM: every element is loaded once and then only added, so the CPU waits for the data most of the time. A modern CPU can process data much faster than DRAM can deliver it (processor–memory gap), and this is why such loops are limited by the memory and not by the arithmetic.

Whether a loop is compute-bound or bandwidth-bound depends on how much work is done per loaded byte. This is also the reason why a faster CPU or more vectorization helps a compute-bound loop, but does not help a bandwidth-bound loop, as the slide says: if you don't optimize the cache usage, vectorization will not matter.

For the optimization of the cache usage the bandwidth-bound computations are the interesting ones. A compute-bound loop does not wait for the memory, so a better cache usage would not change much. In a bandwidth-bound loop the data has to come from the cache instead of from DRAM, which can be reached with better spatial and temporal locality (see task 2).

## Task 2: Temporal and Spatial Locality

Temporal locality means that a memory location that is used once is likely to be used again several times soon. Spatial locality means that if a memory location is used, the program likely uses a location nearby soon.

Both help because of how the memory hierarchy works. The CPU does not load single values from DRAM, but cache lines of 64 bytes (8 doubles or 16 floats on Intel). With good spatial locality the program uses all values of a cache line, for example by reading an array with stride 1 in the order it is stored in memory. So one slow access to DRAM brings in the next 7 doubles for free, and the following 7 accesses are served by the fast L1 cache (about 4 cycles on the Core i7 from the lecture). With poor spatial locality, like a loop over the columns of a row-major matrix (stride N), nearly every access needs a new cache line, and most of the 64 bytes are loaded but not used.

With good temporal locality the data stays in the cache between two uses, so it only has to be loaded from DRAM once and not every time. This works because the caches are small, so the program has to use the data before it is evicted by other data. The example from the lecture is blocking in the matrix-vector product: the vector is split into blocks, so a block stays in the cache while it is used for every row of the matrix, instead of being loaded again for each row.

Both together keep most accesses in the L1 to L3 caches, which are made of SRAM and much faster than DRAM. A program with poor locality gets most of its data from DRAM and becomes bandwidth-bound. In the lecture the memory mountain shows this: the read throughput goes down when the stride grows (slopes of spatial locality) and when the working set no longer fits into a cache level (ridges of temporal locality). I did not measure this on my own CPU.

## Task 3: Streaming Stores

Code: [`task3/streaming_store.cpp`](task3/streaming_store.cpp)

I chose the slide on streaming stores, because it has a claim that I can check: bypassing the cache when writing the result is about 33 percent faster on GCC and Clang. Normally a store to a cache line that is not in the cache first loads the line from RAM (write-allocate), then changes it in the cache and writes it back later. For a result array that is only written, the load is wasted, and the written lines push other data out of the cache. A streaming store (_mm256_stream_pd) writes the data directly to RAM, through a small write-combining buffer, and does not load the line before. The slide gives three conditions: the data is not read before writing, it is not needed soon after, and the code is memory-bound. If they do not hold, streaming stores can make the program much slower, because the next read of the data has to go to RAM.

The program is the example from the lecture (a[i] = b[i] * b[i]). I changed three things compared to the lecture code: an _mm_sfence after the streaming stores, several array sizes, and several repetitions with the best of 7 runs, because a single run of the lecture code also measures the page faults of the first write to a. The result is checked after each size.

Run: g++ -O3 -march=native -fopenmp streaming_store.cpp && ./a.out

Results for a and b with n doubles each, compiled with GCC 16.2.1 on an AMD Ryzen 9 7900 (12 × 1 MB L2, 2 × 32 MB L3), three runs (the ratios differ by less than 3 %):

| n | size of a and b | with cache | bypass cache | speedup |
|---|---|---|---|---|
| 100,000 | 1.6 MB | 0.0165 ms | 0.0281 ms | 0.59× |
| 1,000,000 | 16 MB | 0.18 ms | 0.28 ms | 0.65× |
| 10,000,000 | 160 MB | 5.1 – 5.3 ms | 3.3 ms | 1.56 – 1.60× |
| 100,000,000 | 1600 MB | 54.4 – 55.1 ms | 36.1 – 36.6 ms | 1.50 – 1.51× |

For arrays that fit into the L3 cache the streaming store is about 1.5 times slower, because the normal store writes into the fast cache and the streaming store goes to RAM anyway. For arrays much larger than the cache it is about 1.5 times faster, which is more than the 33 percent of the slide (other machine and compiler, not checked). A possible reason is the traffic to RAM: with the cache every element needs a read of b, a read of a (the write-allocate) and a write of a, so 3 transfers. With the streaming store only 2 are needed, and 3 / 2 = 1.5. Calculated this way both versions reach about 44 GB/s for n = 100,000,000, which would fit, but I did not check the traffic with a performance counter (not measured).

## Task 4: An Overview of Cache Optimization Techniques and Cache-Aware Numerical Algorithms

I chose array padding together with data copying, and the data reuse in the BLAS levels.

### Array padding and data copying
The paper shows that good loops are not enough if the data is placed badly in memory. If two arrays are read in turn, like a[i] * b[i], and the start of both arrays is mapped to the same cache lines, then reading b[i] evicts the line of a that was just loaded, and the next read of a loads it again. Both arrays are read with stride 1, but no loaded value is reused. The paper calls this cross interference. The same can happen inside one array (self interference) if several rows are mapped to the same set of cache lines. The fix is array padding: unused elements are put between the two arrays, or at the end of each row, so the data is mapped to different sets. The pads are usually a multiple of the cache line size, and the price is some extra memory. This is the cache conflict problem from the lecture, where the cache is a hash table with N places per bucket and too many lines for one bucket make it thrash.

Data copying is the same problem in blocked code. A block of a big array is not contiguous in memory, so parts of the block can be mapped to the same cache lines and evict each other, although the block is smaller than the cache. The paper copies the block into a contiguous area first, so every word gets its own place in the cache. But the copy costs time, and in many cases it costs more than it saves, so the paper mentions a compile-time analysis that decides when to copy. I find this interesting because it shows a limit of blocking, which I used in the transposition in lecture 8. A good block size alone does not guarantee that the block stays in the cache, and the bad result for the tile size 128 there could partly be caused by such conflicts (not measured).

### Data reuse in the three BLAS levels
The BLAS library has three levels: vector-vector (for example dot product), matrix-vector and matrix-matrix operations. The paper counts memory accesses and floating-point operations. Level 2 needs O(n²) data accesses for O(n²) operations, so every matrix element is used only once. Level 3 needs O(n²) accesses for O(n³) operations, so every element can be used about n times. For Level 1 there is almost no reuse, and ATLAS leaves it to the compiler. This is the difference between the bandwidth-bound and the compute-bound loops of task 1: Level 1 and 2 are limited by the memory, and Level 3 can be made compute-bound, if it is blocked well. This is why the largest speedups are reached for the matrix multiplication. ATLAS blocks all three loops, so that the blocks are small enough for a matrix multiply that runs completely in the L1 cache, and adds blocking for L2 or L3 on top. For Level 2 the paper shows that blocking lowers the accesses to the vector x from O(n²) to O(n), and keeping y[i] in a register lowers the accesses to y from O(n²) to O(n). This is the matrix-vector product with blocking from the lecture slide. I find this interesting because it explains with numbers why blocking helps so much for the matrix multiplication: there is a lot of data to reuse, and a matrix-vector product has much less of it.
