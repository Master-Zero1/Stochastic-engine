#pragma once // stops compiler from reading the file twice if multiple files
             // include it
#include <array>
#include <bit>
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

class Xoshiro256pp {
private:
  std::array<std::uint64_t, 4> s_;

public:
  constexpr explicit Xoshiro256pp(std::uint64_t seed) noexcept : s_{} {
    SplitMix64 generator(seed);
    for (auto &value : s_) {
      value = generator.next();
    }
  }

  constexpr std::uint64_t next() noexcept {
    const std::uint64_t result = std::rotl(s_[0] + s_[3], 23) + s_[0];

    const std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = std::rotl(s_[3], 45);

    return result;
  }

  constexpr double uniform() noexcept {
    return static_cast<double>(next() >> 11) * 0x1.0p-53;
  }

  constexpr void jump() noexcept {
    constexpr std::array<std::uint64_t, 4> jump_mask{
        0x180ec6d33cfd0abaULL, 0xd5a61266f0c9392cULL, 0xa9582618e03fc9aaULL,
        0x39abdc4529b1661cULL};

    std::uint64_t s0 = 0;
    std::uint64_t s1 = 0;
    std::uint64_t s2 = 0;
    std::uint64_t s3 = 0;

    for (std::uint64_t word : jump_mask) {
      for (int i = 0; i < 64; ++i) {
        if ((word & (std::uint64_t{1} << i)) != 0) {
          s0 ^= s_[0];
          s1 ^= s_[1];
          s2 ^= s_[2];
          s3 ^= s_[3];
        }
        (void)next();
      }
    }

    s_[0] = s0;
    s_[1] = s1;
    s_[2] = s2;
    s_[3] = s3;
  }
};

} // namespace se::core
