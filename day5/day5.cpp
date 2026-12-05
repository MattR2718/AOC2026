#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <limits>
#include <mdspan>
#include <print>
#include <queue>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "input.h"
#include "reflect_print.h"
#include "string_utils.h"
#include "timer.h"

#include <ctre.hpp>

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day5/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

enum OP { APPEND, MULT, DIV, MAP, OCT, BKSP, NOOP };

class Button {
  OP op = NOOP;
  int A = 0;
  int B = 0;

public:
  Button(const std::string_view s) {
    if (s.empty()) {
      return;
    }
    switch (s[0]) {
    case 'o': {
      op = OCT;
      break;
    }
    case 'b': {
      op = BKSP;
      break;
    }
    case '*': {
      op = MULT;
      A = s[1] - '0';
      break;
    }
    case '/': {
      op = DIV;
      A = s[1] - '0';
      break;
    }
    default: {
      if (s.length() > 1) {
        op = MAP;
        A = s[0] - '0';
        B = s[3] - '0';
      } else {
        op = APPEND;
        A = s[0] - '0';
      }
    }
    };
  }

  int app_op(int64_t v, bool p2 = false) const {
    switch (this->op) {
    case APPEND: {
      int64_t tmp = v;
      auto ret = v * int64_t{10} + this->A;
      return (!p2 || ret < 10000) ? ret : tmp;
    }
    case MULT: {
      int64_t tmp = v;
      auto ret = v * this->A;
      return (!p2 || ret < 10000) ? ret : tmp;
    }
    case DIV: {
      int64_t tmp = v;
      auto ret = v / this->A;
      return (!p2 || ret < 10000) ? ret : tmp;
    }
    case MAP: {
      int64_t tmp = v;
      if (v == 0 && A == 0) {
        return B;
      }
      int64_t ret = v;
      int64_t diff = B - A;
      int64_t ts = 1;
      while (v) {
        if (v % int64_t{10} == this->A) {
          ret += ts * diff;
        }
        v /= int64_t{10};
        ts *= int64_t{10};
      }
      return (!p2 || ret < 10000) ? ret : tmp;
    }
    case OCT: {
      int64_t tmp = v;
      int64_t oc = 0;
      int64_t ts = 1;
      while (v) {
        oc += ts * (v % 8);
        v /= 8;
        ts *= 10;
      }
      return (!p2 || oc < 10000) ? oc : tmp;
    }
    case BKSP: {
      int64_t tmp = v;
      auto ret = v / int64_t{10};
      return (!p2 || ret < 10000) ? ret : tmp;
    }
    default:
      return -1;
    }
  }
};

auto parse_input(const std::string_view sv) {
  std::vector<Button> in;

  InputUtils::for_each_line(sv, [&in](const std::string_view &line) {
    if (!line.empty()) {
      // Remove first and last [, ]
      std::string_view l(line.begin() + 1, line.end() - 1);
      in.insert_range(
          in.end(),
          std::views::transform(StringUtils::split(l, std::string_view{"] ["}),
                                [](const auto &s) { return Button(s); }));
    }
  });
  return in;
}

auto solve(const auto &input, int num_presses, bool p2 = false) {
  std::set<int64_t> vals{0};
  std::size_t prev_size = 0;
  for (int i = 0; i < (p2 ? std::numeric_limits<int64_t>::max() : num_presses);
       i++) {
    std::set<int64_t> v2;
    for (const auto &v : vals) {
      for (const auto &b : input) {
        v2.emplace(b.app_op(v, p2));
      }
    }
    vals.insert_range(v2);
    if (p2 && vals.size() == prev_size) {
      break;
    } else if (p2) {
      prev_size = v2.size();
    }
  }
  return std::ranges::fold_left(vals, 0ll, std::plus<int64_t>());
}

auto p12(const auto &input) {
  return std::pair{solve(input, 3), solve(input, 4, true)};
}

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  const auto ct_input = parse_input(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);
  const auto [p1, p2]{
      p12(runtime_input.empty() ? ct_input : parse_input(runtime_input))};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}

// 21921 low
