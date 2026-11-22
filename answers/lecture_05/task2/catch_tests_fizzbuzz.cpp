#include "catch.hpp"
#include <climits>
#include "fizzbuzz.h"

TEST_CASE("zero is not a multiple", "[fizzbuzz]") {
  REQUIRE(fizzbuzz(0) == "0");
}

TEST_CASE("numbers 1 to 15", "[fizzbuzz]") {
  const char *expected[] = {"1",    "2",    "fizz", "4",    "buzz",
                            "fizz", "7",    "8",    "fizz", "buzz",
                            "11",   "fizz", "13",   "14",   "fizzbuzz"};
  for (int i = 1; i <= 15; i++) {
    CAPTURE(i);
    REQUIRE(fizzbuzz(i) == expected[i - 1]);
  }
}

TEST_CASE("multiples up to 1000", "[fizzbuzz]") {
  SECTION("only 3") {
    for (int i = 3; i <= 1000; i += 3)
      if (i % 5) { CAPTURE(i); REQUIRE(fizzbuzz(i) == "fizz"); }
  }
  SECTION("only 5") {
    for (int i = 5; i <= 1000; i += 5)
      if (i % 3) { CAPTURE(i); REQUIRE(fizzbuzz(i) == "buzz"); }
  }
  SECTION("3 and 5") {
    for (int i = 15; i <= 1000; i += 15) { CAPTURE(i); REQUIRE(fizzbuzz(i) == "fizzbuzz"); }
  }
  SECTION("neither 3 nor 5") {
    for (int i = 1; i <= 1000; i++)
      if (i % 3 && i % 5) { CAPTURE(i); REQUIRE(fizzbuzz(i) == std::to_string(i)); }
  }
}

TEST_CASE("negative numbers", "[fizzbuzz]") {
  REQUIRE(fizzbuzz(-1) == "-1");
  REQUIRE(fizzbuzz(-3) == "fizz");
  REQUIRE(fizzbuzz(-5) == "buzz");
  REQUIRE(fizzbuzz(-15) == "fizzbuzz");
  REQUIRE(fizzbuzz(-7) == "-7");
}

TEST_CASE("extreme values", "[fizzbuzz]") {
  REQUIRE(fizzbuzz(INT_MAX) == "2147483647"); // 2^31-1, not a multiple of 3 or 5
  REQUIRE(fizzbuzz(INT_MIN) == "-2147483648");
}
