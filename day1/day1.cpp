#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

#include "input.h"
#include "timer.h"

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day1/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

// Loop over lines in input and parse into move array
constexpr auto parse_vals(const std::string_view sv) {
  std::array<std::pair<int, int>, 1000> nums{};

  InputUtils::for_each_line(sv, [&](const std::string_view line) {
    int d = 0;
    auto [ptr, ec] =
        std::from_chars(line.data(), line.data() + line.size(), d, 10);
    if (ec == std::errc{}) {
      assert(d >= 0 && d < 1000 && "Parsed number out of expected range");
      auto &[n, v]{nums[d]};
      n = d;
      v++;

      if !consteval {
        std::println("{}", d);
      }
    }
  });

  std::vector<std::pair<int, int>> eles(nums.begin(), nums.end());
  std::ranges::partial_sort(
      eles, eles.begin() + 3,
      [](const auto &a, const auto &b) { return a.second > b.second; });

  int p1 = eles[0].first * eles[1].first * eles[2].first;

  std::ranges::partial_sort(
      eles, eles.begin() + 3, [](const auto &a, const auto &b) {
        return (a.second != 0) && (b.second == 0 || a.second < b.second);
      });

  int p2 = eles[0].first * eles[1].first * eles[2].first;

  return std::pair{p1, p2};
}

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day1");

  constexpr auto ct_res = parse_vals(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);
  const auto [p1,
              p2]{runtime_input.empty() ? ct_res : parse_vals(runtime_input)};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}
