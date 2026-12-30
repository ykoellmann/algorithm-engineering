#include "aligned_allocator.h"
#include <algorithm>
#include <immintrin.h>
#include <iostream>
#include <omp.h>
#include <vector>

template <class T>
using aligned_vector = std::vector<T, alligned_allocator<T, 64>>;

void store_with_cache(double *__restrict__ a, double *__restrict__ b, int n) {
#pragma omp simd aligned(a, b : 64)
  for (int i = 0; i < n; ++i) {
    a[i] = b[i] * b[i];
  }
}

void store_bypass_cache(double *__restrict__ a, double *__restrict__ b, int n) {
  auto bv = (__m256d *)b;
  for (int i = 0; i < n / 4; ++i) {
    auto result = _mm256_mul_pd(bv[i], bv[i]);
    _mm256_stream_pd(&a[i * 4], result);
  }
  _mm_sfence(); // make the streaming stores visible
}

int main() {
  using namespace std;
  for (int n : {100000, 1000000, 10000000, 100000000}) {
    aligned_vector<double> a(n, 0.0);
    aligned_vector<double> b(n, 2.0);
    int reps = max(1, 400000000 / n);
    double best_cache = 1e9, best_stream = 1e9;
    for (int run = 0; run < 7; ++run) {
      auto start = omp_get_wtime();
      for (int r = 0; r < reps; ++r) {
        store_with_cache(a.data(), b.data(), n);
      }
      best_cache = min(best_cache, (omp_get_wtime() - start) / reps);
      start = omp_get_wtime();
      for (int r = 0; r < reps; ++r) {
        store_bypass_cache(a.data(), b.data(), n);
      }
      best_stream = min(best_stream, (omp_get_wtime() - start) / reps);
    }
    cout << "n = " << n << " (" << n * 16 / 1000000.0 << " MB): with cache "
         << best_cache * 1000 << " ms, bypass cache " << best_stream * 1000
         << " ms, ratio " << best_cache / best_stream << endl;
    if (a[n - 1] != 4.0) cout << "failed!" << endl;
  }
}
