#include "aligned_allocator.h"
#include <algorithm>
#include <immintrin.h>
#include <iostream>
#include <omp.h>
#include <vector>

template <class T>
using aligned_vector = std::vector<T, alligned_allocator<T, 64>>;

// out-of-place transposition b = a^T of an n x n matrix, n divisible by 8

void transpose_naive(const float *a, float *b, int n) {
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      b[j * n + i] = a[i * n + j];
}

// same, but in tiles of bs x bs elements (cache blocking)
void transpose_blocked(const float *a, float *b, int n, int bs) {
  for (int ii = 0; ii < n; ii += bs)
    for (int jj = 0; jj < n; jj += bs)
      for (int i = ii; i < ii + bs; ++i)
        for (int j = jj; j < jj + bs; ++j)
          b[j * n + i] = a[i * n + j];
}

// transpose one 8 x 8 tile with AVX2 (same steps as in transposition8x8.cpp)
inline void tile8(const float *a, float *b, int n) {
  __m256 r0 = _mm256_load_ps(a), r1 = _mm256_load_ps(a + n);
  __m256 r2 = _mm256_load_ps(a + 2 * n), r3 = _mm256_load_ps(a + 3 * n);
  __m256 r4 = _mm256_load_ps(a + 4 * n), r5 = _mm256_load_ps(a + 5 * n);
  __m256 r6 = _mm256_load_ps(a + 6 * n), r7 = _mm256_load_ps(a + 7 * n);
  __m256 t0 = _mm256_unpacklo_ps(r0, r1), t1 = _mm256_unpackhi_ps(r0, r1);
  __m256 t2 = _mm256_unpacklo_ps(r2, r3), t3 = _mm256_unpackhi_ps(r2, r3);
  __m256 t4 = _mm256_unpacklo_ps(r4, r5), t5 = _mm256_unpackhi_ps(r4, r5);
  __m256 t6 = _mm256_unpacklo_ps(r6, r7), t7 = _mm256_unpackhi_ps(r6, r7);
  __m256 s0 = _mm256_shuffle_ps(t0, t2, 0x44), s1 = _mm256_shuffle_ps(t0, t2, 0xEE);
  __m256 s2 = _mm256_shuffle_ps(t1, t3, 0x44), s3 = _mm256_shuffle_ps(t1, t3, 0xEE);
  __m256 s4 = _mm256_shuffle_ps(t4, t6, 0x44), s5 = _mm256_shuffle_ps(t4, t6, 0xEE);
  __m256 s6 = _mm256_shuffle_ps(t5, t7, 0x44), s7 = _mm256_shuffle_ps(t5, t7, 0xEE);
  _mm256_store_ps(b, _mm256_permute2f128_ps(s0, s4, 0x20));
  _mm256_store_ps(b + n, _mm256_permute2f128_ps(s1, s5, 0x20));
  _mm256_store_ps(b + 2 * n, _mm256_permute2f128_ps(s2, s6, 0x20));
  _mm256_store_ps(b + 3 * n, _mm256_permute2f128_ps(s3, s7, 0x20));
  _mm256_store_ps(b + 4 * n, _mm256_permute2f128_ps(s0, s4, 0x31));
  _mm256_store_ps(b + 5 * n, _mm256_permute2f128_ps(s1, s5, 0x31));
  _mm256_store_ps(b + 6 * n, _mm256_permute2f128_ps(s2, s6, 0x31));
  _mm256_store_ps(b + 7 * n, _mm256_permute2f128_ps(s3, s7, 0x31));
}

// 8 x 8 AVX2 tiles, grouped in blocks of bs x bs elements
void transpose_avx2(const float *a, float *b, int n, int bs) {
  for (int ii = 0; ii < n; ii += bs)
    for (int jj = 0; jj < n; jj += bs)
      for (int i = ii; i < ii + bs; i += 8)
        for (int j = jj; j < jj + bs; j += 8)
          tile8(a + i * n + j, b + j * n + i, n);
}

template <class F>
double best_time(F f, int runs = 7) {
  double best = 1e9;
  for (int r = 0; r < runs; ++r) {
    double start = omp_get_wtime();
    f();
    best = std::min(best, omp_get_wtime() - start);
  }
  return best;
}

int main() {
  for (int n : {512, 4096, 16384}) {
    aligned_vector<float> a((size_t)n * n), b((size_t)n * n), c((size_t)n * n);
    for (size_t i = 0; i < a.size(); ++i) a[i] = i;
    transpose_naive(a.data(), c.data(), n); // reference
    double t_naive = best_time([&] { transpose_naive(a.data(), b.data(), n); });
    std::cout << "n = " << n << ", naive: " << t_naive * 1e3 << " ms\n";
    for (int bs : {8, 32, 64, 128}) {
      double t1 = best_time([&] { transpose_blocked(a.data(), b.data(), n, bs); });
      bool ok1 = b == c;
      double t2 = best_time([&] { transpose_avx2(a.data(), b.data(), n, bs); });
      bool ok2 = b == c;
      std::cout << "  block " << bs << ": scalar " << t1 * 1e3 << " ms, avx2 "
                << t2 * 1e3 << " ms" << ((ok1 && ok2) ? "" : "  FAILED") << "\n";
    }
  }
}
