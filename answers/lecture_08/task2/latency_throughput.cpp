#include <immintrin.h>
#include <iostream>
#include <omp.h>

// K independent chains of fused-multiply-adds on 256-bit vectors.
// Every chain depends on its own previous result (latency bound),
// different chains do not depend on each other (throughput bound).
template <int K>
double run(long iterations) {
  __m256 acc[K];
  for (int k = 0; k < K; ++k) acc[k] = _mm256_set1_ps(1.0f + k);
  const __m256 b = _mm256_set1_ps(0.999f);
  const __m256 c = _mm256_set1_ps(0.001f);

  double start = omp_get_wtime();
  for (long i = 0; i < iterations; ++i) {
#pragma GCC unroll 16
    for (int k = 0; k < K; ++k) {
      acc[k] = _mm256_fmadd_ps(acc[k], b, c);
    }
  }
  double time = omp_get_wtime() - start;

  // use the results, otherwise the compiler removes the loop
  __m256 sum = acc[0];
  for (int k = 1; k < K; ++k) sum = _mm256_add_ps(sum, acc[k]);
  float out[8];
  _mm256_storeu_ps(out, sum);
  if (out[0] < 0) std::cout << "unexpected\n";
  return time * 1e9 / (double(iterations) * K); // ns per fmadd
}

int main() {
  long n = 200000000;
  std::cout << "independent chains | ns per fmadd\n";
  std::cout << 1 << " " << run<1>(n) << "\n";
  std::cout << 2 << " " << run<2>(n) << "\n";
  std::cout << 4 << " " << run<4>(n) << "\n";
  std::cout << 8 << " " << run<8>(n) << "\n";
  std::cout << 12 << " " << run<12>(n) << "\n";
  std::cout << 16 << " " << run<16>(n) << "\n";
}
