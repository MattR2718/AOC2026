#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <print>
#include <ranges>
#include <set>
#include <string_view>
#include <utility>
#include <vector>

#include "input.h"
#include "timer.h"

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day3/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

constexpr auto parse_vals(const std::string_view sv) {
  int p1 = 0, p2 = 0;

  auto points =
      sv | std::views::split('\n') | std::views::enumerate |
      std::views::transform([](auto row_pair) {
        auto [y, line] = row_pair;
        return line | std::views::enumerate |
               std::views::filter(
                   [](auto col_pair) { return std::get<1>(col_pair) == '#'; }) |
               std::views::transform([y](auto col_pair) {
                 return std::pair{static_cast<int>(std::get<0>(col_pair)),
                                  static_cast<int>(y)};
               });
      }) |
      std::views::join | std::ranges::to<std::vector>();

  auto stride =
      std::ranges::distance(sv.begin(), std::ranges::find(sv, '\n')) + 1;

  auto p1_ps = std::views::cartesian_product(points, points) |
               std::views::filter([](auto v) {
                 auto [a, b]{v};
                 return std::get<0>(a) < std::get<0>(b) &&
                        std::get<1>(a) == std::get<1>(b);
               }) |
               std::views::filter([&sv, &stride](auto v) {
                 auto [a, b]{v};
                 auto len = std::get<0>(b) - std::get<0>(a);
                 auto y1 = std::get<1>(a) + len;
                 auto y2 = std::get<1>(b) + len;
                 return static_cast<std::size_t>(y1) < sv.length() / stride &&
                        static_cast<std::size_t>(y2) < sv.length() / stride &&
                        sv[std::get<0>(a) + y1 * stride] == '#' &&
                        sv[std::get<0>(b) + y2 * stride] == '#';
               });
  auto p1 = std::ranges::distance(p1_ps);

  auto diag_ps =
      std::views::cartesian_product(points, points) |
      std::views::filter([](auto v) {
        auto [a, b]{v};
        return std::get<0>(a) < std::get<0>(b) &&
               std::get<1>(a) < std::get<1>(b);
      }) |
      std::views::transform([](auto v) {
        auto [a, b]{v};
        return std::tuple{a, b, std::get<0>(b) - std::get<0>(a),
                          std::get<1>(b) - std::get<1>(a)};
      }) |
      std::views::filter([&sv, &stride](auto v) {
        auto [a, b, dx, dy]{v};
        auto l = std::pair{std::get<0>(a) - dy, std::get<1>(a) + dx};
        auto d = std::pair{std::get<0>(b) - dy, std::get<1>(b) + dx};
        auto valid = [&sv, &stride](auto v) {
          auto [x, y]{v};
          return x >= 0 && y >= 0 && static_cast<long int>(x) < stride &&
                 static_cast<std::size_t>(y) < sv.length() / stride &&
                 sv[x + y * stride] == '#';
        };
        return valid(l) && valid(d);
      });
  auto p2 = std::ranges::distance(diag_ps);

  return std::pair{p1, p1 + p2};
}

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  constexpr auto ct_res = parse_vals(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);
  const auto [p1,
              p2]{runtime_input.empty() ? ct_res : parse_vals(runtime_input)};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}
