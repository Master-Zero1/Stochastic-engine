#include <catch2/catch_test_macros.hpp>

TEST_CASE("Smoke test verifies Catch2 harness", "[smoke]") {
  REQUIRE(1 + 1 == 2);
}