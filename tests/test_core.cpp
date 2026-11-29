#include "se/core/rng.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstdint>

TEST_CASE("SplitMix64 core properties", "[core][rng]") {
  se::core::SplitMix64 a(42);
  se::core::SplitMix64 b(42);

  for (int i = 0; i < 100; i++) {
    REQUIRE(a.next() == b.next());
  }

  se::core::SplitMix64 gen(0);
  std::uint64_t x1 = gen.next();
  std::uint64_t x2 = gen.next();

  REQUIRE(x1 != 0);
  REQUIRE(x1 != x2);

  se::core::SplitMix64 zero(0);
  se::core::SplitMix64 one(1);
  REQUIRE(zero.next() != one.next());

  STATIC_REQUIRE(se::core::SplitMix64(42).next() != 0);

  std::uint64_t differing_bits = 0;
  for (std::uint64_t s = 0; s < 10000; s++) {

    se::core::SplitMix64 seed_1(s);
    se::core::SplitMix64 seed_2(s + 1);

    std::uint64_t a1 = seed_1.next();
    std::uint64_t b1 = seed_2.next();

    std::uint64_t xor_value = a1 ^ b1;
    while (xor_value != 0) {
      differing_bits += xor_value & 1;
      xor_value >>= 1;
    }
  }

  double average = static_cast<double>(differing_bits) / 10000.0;
  REQUIRE(average >= 31.0);
  REQUIRE(average <= 33.0);
}