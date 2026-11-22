cmake_minimum_required(VERSION 3.10 FATAL_ERROR)
# C library, so the language C is needed here
project(quantize LANGUAGES C)

find_package(OpenMP REQUIRED)

file(GLOB QUANTIZE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
add_library(quantize STATIC ${QUANTIZE_SOURCES})
target_include_directories(quantize PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(quantize PUBLIC OpenMP::OpenMP_C)
