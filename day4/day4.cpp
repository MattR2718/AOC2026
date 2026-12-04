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

  InputUtils::for_each_line(sv,
                            [&in](const auto &line) { in.emplace_back(line); });
  return in;
}

struct Shortest {
  using is_transparent = void;

  static constexpr bool operator()(std::string_view a,
                                   std::string_view b) noexcept {
    return a.size() > b.size();
  }
};

std::vector<std::string> get_next_to_push(const std::string_view bc,
                                          const auto &i,
                                          const std::string curr) {
  std::vector<std::string> r;
  if (i == bc.length()) {
    return std::vector<std::string>{};
  } else if (bc[i] != '?') {
    return std::vector<std::string>{curr + bc[i]};
  } else {
    static std::string cols = "roygbv";
    int curr_idx = curr.length();
    for (const auto c : cols) {
      r.emplace_back(curr + c);
    }
  }
  return r;
}

bool check(const std::string_view bc, const std::string_view curr) {
  for (std::size_t i = 0; i < bc.length(); i++) {
    if (bc[i] != curr[i % curr.length()] && bc[i] != '?') {
      return false;
    }
  }
  return true;
}

auto p1(const auto input) {
  uint64_t p1_v = 0;

  std::size_t pm = 0;
  std::size_t m = 0;

  for (const auto &bc : input) {
    std::println("Current Barcode: {}", bc);
    std::priority_queue<std::string, std::vector<std::string>, Shortest> pq;
    pq.push_range(get_next_to_push(bc, 0, ""));
    while (!pq.empty()) {
      auto curr = pq.top();
      pq.pop();
      std::println("\tCurr: {}", curr);

      m = std::max(m, curr.length());
      if (m != pm) {
        std::println("Length: {}", m);
        pm = m;
      }

      if (check(bc, curr)) {
        p1_v += curr.length();
        break;
      } else {
        pq.push_range(get_next_to_push(bc, curr.length(), curr));
      }
    }
  }

  return p1_v;
}

auto solve(const auto &input) {
  std::println("{}", input);
  auto p2_line = input | std::views::join | std::ranges::to<std::string>();
  std::vector<std::string_view> p2 = {p2_line};
  return std::pair{p1(input), 0};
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
