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
#embed "../inputs/day2/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

enum col { R = 0, O, Y, G, B, V };

constexpr auto parse_vals(const std::string_view sv) {
  std::array<std::array<int, 6>, 6> mp;
  for (int i = 0; i < 6; i++) {
    mp[i] = {6, 1, 2, 3, 4, 5};
    std::ranges::rotate(mp[i], mp[i].end() - i);
  }

  uint64_t p1 = 0ull;

  std::array<int, 6> col_counts{};

  for (std::string_view::size_type i = 0; i < sv.length() - 1; i++) {
    int idx = ((int)i) - 1;
    auto c_to_col = [](char c) {
      switch (c) {
      case 'r':
        return R;
      case 'o':
        return O;
      case 'y':
        return Y;
      case 'g':
        return G;
      case 'b':
        return B;
      case 'v':
        return V;
      }
      return R;
    };
    auto curr = (idx == -1) ? R : c_to_col(sv[idx]);
    auto next = c_to_col(sv[idx + 1]);

    col_counts[next]++;

    p1 += mp[curr][next];
    curr = next;
  }

  col_counts[0]++;

  // Sum up all of the c -> c colours (e.g. r -> r)
  uint64_t p2 = std::ranges::fold_left(col_counts, 0ull, [](auto s, auto v) {
    return s + (v == 0 ? 0 : (v - 1) * 6);
  });

  // Handle the moves from c1 -> c2, finding the largest for each step
  auto curr = R;
  while (!std::ranges::all_of(col_counts, [](auto v) { return v == 0; })) {
    col_counts[curr] = 0;
    int mx = 0;
    auto next = curr;
    for (int i = 0; i < 6; i++) {
      if (col_counts[i]) {
        if (mp[curr][i] > mx) {
          mx = mp[curr][i];
          next = (col)i;
        }
      }
    }
    p2 += mx;
    curr = next;
  }

  return std::pair{p1, p2};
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
