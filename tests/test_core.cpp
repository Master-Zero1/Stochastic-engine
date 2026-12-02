#include "se/core/rng.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cmath>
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

TEST_CASE("xoshiro256pp core properties", "[core][rng]") {
  se::core::Xoshiro256pp a(42);
  se::core::Xoshiro256pp b(42);

  for (int i = 0; i < 100; i++) {
    REQUIRE(a.next() == b.next());
  }

  STATIC_REQUIRE(se::core::Xoshiro256pp(42).next() != 0);

  se::core::Xoshiro256pp x1(42);
  se::core::Xoshiro256pp x2(42);

  x1.jump();
  REQUIRE(x1.next() != x2.next());
  x2.jump();

  for (std::size_t i = 0; i < 100; i++) {
    REQUIRE(x1.next() == x2.next());
  }

  se::core::Xoshiro256pp gen(42);
  double stat = 0.0;
  double cov = 0.0;
  double rho = 0.0;
  double sum = 0.0;
  double sum_sq = 0.0;
  double sum_prod = 0.0;
  double prev = 0.0;

  constexpr std::size_t n_samples = 1'000'000;
  constexpr double n_double = static_cast<double>(n_samples);

  std::array<std::size_t, 20> bins{};

  bool in_bound = true;

  for (std::size_t i = 0; i < n_samples; i++) {
    double xi = gen.uniform();
    sum += xi;
    sum_sq += xi * xi;
    if (i > 0) {
      sum_prod += prev * xi;
    }
    prev = xi;
    if (xi < 0.0 || xi >= 1.0) {
      in_bound = false;
      continue;
    }
    const std::size_t idx = static_cast<std::size_t>(xi * 20.0);
    ++bins[idx];
  }
  REQUIRE(in_bound);

  const double mean = sum / n_double;
  const double variance = (sum_sq / n_double) - (mean * mean);

  constexpr double expected = n_double / 20.0;
  for (std::size_t count : bins) {
    const double diff = static_cast<double>(count) - expected;
    stat += (diff * diff) / expected;
  }

  cov = (sum_prod / static_cast<double>(n_samples - 1)) - (mean * mean);
  rho = cov / variance;

  REQUIRE(std::abs(mean - 0.5) <= 0.002);
  REQUIRE(std::abs(variance - (1.0 / 12.0)) <= 0.002);
  REQUIRE(stat <= 43.82);
  REQUIRE(rho <= 0.01);
  REQUIRE(rho >= -0.01);
}