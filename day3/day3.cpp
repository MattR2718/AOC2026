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

auto parse_vals(const std::string_view sv) {
  std::vector<std::pair<int, int>> points;
  int stride = 0;

  {
    Timer::ScopedTimer t_("Parse Into Points");
    points =
        sv | std::views::split('\n') | // Split into lines
        std::views::enumerate |        // Pair with row idx
        std::views::transform([](auto row_pair) {
          auto [y, line] = row_pair;
          return line |
                 std::views::enumerate | // Split line into idx, char pair
                 std::views::filter([](auto col_pair) { // Filter for only trees
                   return std::get<1>(col_pair) == '#';
                 }) |
                 std::views::transform( // Transform into tree coord x, ypair
                     [y](auto col_pair) {
                       return std::pair{static_cast<int>(std::get<0>(col_pair)),
                                        static_cast<int>(y)};
                     });
        }) |
        std::views::join |
        std::ranges::to<std::vector>(); // Concatenate all rows into single
                                        // vector

    // Get grid width
    stride = std::ranges::distance(sv.begin(), std::ranges::find(sv, '\n')) + 1;
  }

  std::pair<int, int> ret;
  {
    Timer::ScopedTimer t_("Parts 1 + 2");
    ret = std::ranges::fold_left(        // Sum up all squares
        points | std::views::enumerate | // Convert points to idx, point
            std::views::transform([&](const auto v) {
              auto [i, a]{v};
              return points |
                     std::views::drop(i + 1) | // Skip first i + 1 elements as
                                               // trees sorted by y then x
                     std::views::transform([a](const auto &v) {
                       // Pair up trees into potential top corners
                       return std::pair{a, v};
                     });
            }) |
            std::views::join | // Join into single list of pairs
            std::views::filter(
                [](auto v) { // Filter so order of points is clockwise
                  auto [a, b]{v};
                  return std::get<0>(a) < std::get<0>(b) &&
                         std::get<1>(a) <= std::get<1>(b);
                }) |
            std::views::filter([&sv,
                                &stride](auto v) { // Filter by valid squares
                                                   // Separate points
              auto [a, b]{v};
              // Get change in x and y between top corners
              auto dx = std::get<0>(b) - std::get<0>(a);
              auto dy = std::get<1>(b) - std::get<1>(a);
              // Calculate corresponding bottom corners
              auto l = std::pair{std::get<0>(a) - dy, std::get<1>(a) + dx};
              auto d = std::pair{std::get<0>(b) - dy, std::get<1>(b) + dx};
              // Check that bottom corners are in the grid and trees
              auto valid = [&sv, &stride](auto v) {
                auto [x, y]{v};
                return x >= 0 && y >= 0 && static_cast<long int>(x) < stride &&
                       static_cast<std::size_t>(y) < sv.length() / stride &&
                       sv[x + y * stride] == '#';
              };
              // Only keep top corners that are the top of valid squares
              return valid(l) && valid(d);
            }),
        std::pair{0, 0}, // Fold left initial value of p1: 0, p2: 0
        [](auto acc, auto v) {
          std::get<1>(acc)++; // P2 count for every square
          auto [a, b]{v};
          // P1 only for axis aligned squares
          std::get<0>(acc) += std::get<1>(a) == std::get<1>(b) ? 1 : 0;
          return acc;
        });
  }

  return ret;
}

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day3");

  std::string runtime_input = "";

  {
    Timer::ScopedTimer t_("Read Input From std::cin");
    runtime_input = InputUtils::read_runtime_override(argc, argv);
    assert(!runtime_input.empty());
  }
  const auto [p1, p2]{parse_vals(runtime_input)};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}
