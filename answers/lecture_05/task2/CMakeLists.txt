cmake_minimum_required(VERSION 3.10 FATAL_ERROR)
project(test_fizzbuzz LANGUAGES CXX)

if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif ()

add_subdirectory(fizzbuzz)
add_subdirectory(catch)

add_executable(fizzbuzz_tests catch_main.cpp catch_tests_fizzbuzz.cpp)
target_link_libraries(fizzbuzz_tests PRIVATE fizzbuzz catch)

# lets "ctest" run the tests
enable_testing()
add_test(NAME fizzbuzz_tests COMMAND fizzbuzz_tests)
