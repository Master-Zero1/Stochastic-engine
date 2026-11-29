#pragma once // stops compiler from reading the file twice if multiple files
             // include it
#include <cstdint>

namespace se::core {

class SplitMix64 {
private:
  std::uint64_t state_;

public:
  constexpr explicit SplitMix64(std::uint64_t seed) noexcept
      : state_(
            seed) { // constructor to take the seed and store it in the state_
  }

  constexpr std::uint64_t next() noexcept {
    state_ += 0x9e3779b97f4a7c15ULL;

    std::uint64_t z = state_;

    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;

    return z ^ (z >> 31);
  }
};
} // namespace se::core