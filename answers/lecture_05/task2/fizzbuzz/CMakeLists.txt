cmake_minimum_required(VERSION 3.10 FATAL_ERROR)
project(fizzbuzz LANGUAGES CXX)

add_library(fizzbuzz STATIC include/fizzbuzz.h src/fizzbuzz.cpp)
target_include_directories(fizzbuzz PUBLIC include)
# std::to_string and auto need C++11
target_compile_features(fizzbuzz PUBLIC cxx_std_11)
