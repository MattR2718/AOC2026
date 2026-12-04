#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <cmath>
#include <print>
#include <queue>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "input.h"
#include "timer.h"

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day4/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

enum col { R = 0, O, Y, G, B, V };

auto parse_input(const std::string_view sv) {
  std::vector<std::string_view> in;

  InputUtils::for_each_line(sv, [&in](const auto &line) {
    if (!line.empty()) {
      in.emplace_back(line);
    }
  });
  return in;
}

struct Shortest {
  using is_transparent = void;

  static constexpr bool operator()(std::string_view a,
                                   std::string_view b) noexcept {
    return a.size() > b.size();
  }
};

auto p1(const auto input) {
  uint64_t p1_v = 0;

  for (const auto &bc : input) {
    uint64_t len = 0;
    bool valid = false;
    while (!valid) {
      len++;
      std::vector<std::set<char>> buckets(len);

      for (std::size_t i = 0; i < bc.length(); i += len) {
        for (std::size_t j = 0; j < len; j++) {
          if (i + j < bc.length()) {
            buckets[j].emplace(bc[i + j]);
          }
        }
      }

      valid = std::ranges::all_of(buckets, [](const std::set<char> &s) {
        return s.empty() || s.size() == 1 || (s.size() == 2 && s.contains('?'));
      });
    }
    p1_v += len;
  }

  return p1_v;
}

auto solve(const auto &input) {
  auto p2_line = input | std::views::join | std::ranges::to<std::string>();
  std::vector<std::string_view> p2 = {p2_line};
  return std::pair{p1(input), p1(p2)};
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
