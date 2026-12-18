#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <print>
#include <queue>
#include <ranges>
#include <set>
#include <stack>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "input.h"
#include "reflect_print.h"
#include "string_utils.h"
#include "timer.h"

#include <ctre.hpp>

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day8/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

struct input_t {
  std::string seed = "";
  int start = 0;
  int len = 0;
};

auto parse_input(const std::string_view sv) {
  input_t in;

  InputUtils::for_each_line(sv, [&in](const std::string_view line) {
    if (!line.empty()) {

      if (auto [whole, seed] = ctre::match<R"(Seed: (.+))">(line)) {
        in.seed = seed.to_view();
      } else if (auto [whole, val] =
                     ctre::match<R"(Password start: (\d+))">(line)) {
        in.start = val.to_number();
      } else if (auto [whole, val] =
                     ctre::match<R"(Password length: (\d+))">(line)) {
        in.len = val.to_number();
      }
    }
  });
  std::println("{:p}", in);
  return in;
}

int64_t len(const input_t &in, int64_t N) {
  return static_cast<int64_t>(in.seed.length()) + ((N + 1) * N) / 2;
}

int min_N(const input_t &in, int64_t n) {
  const int64_t L = static_cast<int64_t>(in.seed.length());
  if (n < L) {
    return 0;
  }
  const double disc = 1.0 + 8.0 * (static_cast<double>(n) - L);
  int N = static_cast<int64_t>(std::floor(0.5 * (-1.0 + std::sqrt(disc)))) + 1;

  // Guard against floating-point rounding near exact squares
  while (N > 0 && len(in, N - 1) > n) {
    --N;
  }
  while (len(in, N) <= n) {
    ++N;
  }

  return N;
}

void next_n(int64_t &n, const int64_t N, const input_t &in) {
  n = 2 * N - 2 - n + len(in, N - 1);
}

char get_letter(const input_t &in, int64_t n) {
  int64_t N = min_N(in, n);
  while (min_N(in, n) > 0) {
    N = min_N(in, n);
    next_n(n, N, in);
  }
  assert(n >= 0);
  assert(n < static_cast<int64_t>(in.seed.length()));
  return in.seed[n];
}

auto p1(const auto &input, int64_t offset = 0) {
  std::string ret = "";

  for (int64_t n = input.start + offset; n < input.start + input.len + offset;
       n++) {
    ret += std::string{get_letter(input, n - 1)};
  }

  return ret;
}

auto solve(const auto &input) {
  return std::pair{p1(input), p1(input, 100000000000000)};
}

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  const auto ct_input = parse_input(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);
  const auto [p1, p2]{
      solve(runtime_input.empty() ? ct_input : parse_input(runtime_input))};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}
