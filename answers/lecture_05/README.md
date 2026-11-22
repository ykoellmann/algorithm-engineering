# Lecture 05 – CMake and Optimization Process

## Task 1: QuantPNG with CMake

Code: [`task1/CMakeLists.txt`](task1/CMakeLists.txt), [`task1/lodepng/CMakeLists.txt`](task1/lodepng/CMakeLists.txt), [`task1/quantize/CMakeLists.txt`](task1/quantize/CMakeLists.txt)

- `lodepng` and `quantize` are static libraries. `quantize` is written in C, so its `project` only uses `LANGUAGES C`.
- Both libraries add their own folder as `PUBLIC` include directory. This is why `main.cpp` can use `#include "lodepng.h"` and `#include "libimagequant.h"` without the folder name.
- `quantize` links `OpenMP::OpenMP_C` as `PUBLIC`, because `kmeans.c` uses OpenMP (replaces `-fopenmp` from the Makefile).
- The top `CMakeLists.txt` adds both folders with `add_subdirectory` and links them `PRIVATE` to `quantpng`.

Results, compiled with GCC 16.2.1 and CMake 4.5.0: `pluto.png` (789,575 bytes) is converted to a 256-color PNG with 208,430 bytes, identical to the output of the Makefile build.

## Task 2: Static FizzBuzz Library with Catch2

Code: [`task2/fizzbuzz/CMakeLists.txt`](task2/fizzbuzz/CMakeLists.txt), [`task2/CMakeLists.txt`](task2/CMakeLists.txt), [`task2/catch_tests_fizzbuzz.cpp`](task2/catch_tests_fizzbuzz.cpp)

- `fizzbuzz` is a static library with the interface in `include/` (`PUBLIC` include directory) and the implementation in `src/`. `cxx_std_11` is set as `PUBLIC` compile feature, because the code needs at least C++11.
- `fizzbuzz_tests` links `fizzbuzz` and `catch` as `PRIVATE`.
- The tests cover 0, negative numbers, multiples of 3, 5 and 15, all other numbers up to 1000 and `INT_MAX` / `INT_MIN`.

Result: `All tests passed (1023 assertions in 5 test cases)`.
