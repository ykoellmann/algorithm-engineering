#include "fizzbuzz.h"

std::string fizzbuzz(int number) {
  if (number != 0) {
    const bool by3 = number % 3 == 0;
    const bool by5 = number % 5 == 0;
    if (by3 && by5) return "fizzbuzz";
    if (by5) return "buzz";
    if (by3) return "fizz";
  }
  return std::to_string(number);
}
