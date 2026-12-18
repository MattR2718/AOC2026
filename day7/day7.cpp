#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
#include <print>
#include <queue>
#include <ranges>
#include <set>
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
#embed "../inputs/day7/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

struct point_t {
  int x = 0, y = 0;

  friend point_t operator+(point_t lhs, const point_t &p) {
    return point_t{lhs.x + p.x, lhs.y + p.y};
  }

  friend point_t operator-(point_t lhs, const point_t &p) {
    return point_t{lhs.x - p.x, lhs.y - p.y};
  }

  friend point_t operator/(point_t lhs, int v) {
    return point_t{lhs.x / v, lhs.y / v};
  }

  friend point_t operator*(point_t lhs, int v) {
    return point_t{lhs.x * v, lhs.y * v};
  }
};

struct from_t {
  point_t offset{};
  std::string from = "";
};

struct between_t {
  std::string p1 = "", p2 = "";
};

struct input_t {
  std::vector<std::pair<std::string, point_t>> known;
  std::vector<std::pair<std::string, from_t>> from;
  std::vector<std::pair<std::string, between_t>> between;
};

auto parse_input(const std::string_view sv) {
  input_t in;

  InputUtils::for_each_line(sv, [&in](const std::string_view line) {
    if (!line.empty()) {

      if (auto [whole, name, x, y] =
              ctre::match<R"((\w+) is at (\-?\d+),(\-?\d+))">(line)) {
        in.known.push_back(std::make_pair(
            name.to_string(), point_t{x.to_number(), y.to_number()}));
      }
      if (auto [whole, target, dx, dy, origin] =
              ctre::match<R"((\w+) is \+?([\-]?\d+),\+?([\-]?\d+) from (\w+))">(
                  line)) {
        in.from.push_back(std::make_pair(
            target.to_string(),
            from_t{dx.to_number(), dy.to_number(), origin.to_string()}));
      }
      if (auto [whole, target, first, second] =
              ctre::match<R"((\w+) is between (\w+) and (\w+))">(line)) {
        in.between.push_back(
            std::make_pair(target.to_string(),
                           between_t{first.to_string(), second.to_string()}));
      }
    }
  });

  return in;
}
void write_lp_file(const input_t &input) {
  std::ostringstream file_data;
  std::set<std::string_view> names;

  // Known
  for (const auto &[name, p] : input.known) {
    std::println(file_data, "{}_x = {};", name, p.x);
    std::println(file_data, "{}_y = {};", name, p.y);
    names.insert(name);
  }

  // from
  for (const auto &[name, from] : input.from) {
    std::println(file_data, "{}_x - {}_x = {};", name, from.from,
                 from.offset.x);
    std::println(file_data, "{}_y - {}_y = {};", name, from.from,
                 from.offset.y);
    names.insert(name);
    names.insert(from.from);
  }

  // between
  for (const auto &[name, between] : input.between) {
    std::println(file_data, "{}_x + {}_x - 2 *{}_x = 0;", between.p1,
                 between.p2, name);
    std::println(file_data, "{}_y + {}_y - 2 *{}_y = 0;", between.p1,
                 between.p2, name);
    names.insert(name);
    names.insert(between.p1);
    names.insert(between.p2);
  }
  std::ofstream f("day7.lp");
  f << std::format("min: 0;\n") << file_data.str();

  // Allow negative coordinates
  for (auto v : names) {
    if (std::ranges::all_of(input.known, [&](auto kn) {
          auto [nam, p]{kn};
          return nam != std::string(v);
        })) {
      std::println(f, "free {}_x, {}_y;", v, v);
    }
  }
}
/*
auto eval_tag(std::string tag, input_t &in) {
  // std::println("SEARCHING FOR: {}", tag);
  if (in.known.contains(tag)) {
    return in.known.at(tag);
  } else if (in.from.contains(tag)) {
    return in.known[tag] =
               in.from.at(tag).offset + eval_tag(in.from.at(tag).from, in);
    // return in.known.at(tag);
  } else if (in.between.contains(tag)) {
    return in.known[tag] = (eval_tag(in.between.at(tag).p1, in) +
                            eval_tag(in.between.at(tag).p2, in)) /
                           2;
    // return in.known.at(tag);
  } else {
    return point_t{};
    std::println("-------");
    // Find when it is part of another combination
    for (const auto &[k, v] : in.between) {
      if (v.p1 == tag) {
        // k is between tag and v.p2
        //  v.p2 - 2 * (v.p2 - k) = tag
        //  -v.p2 + 2k = tag
        //  tag = 2 * k - v.p2
        std::println("{} is between {} and {}", k, tag, v.p2);
        // return in.known[tag] = (eval_tag(k, in) * 2) - eval_tag(v.p2, in);
      } else if (v.p2 == tag) {
        // k is between v.p1 and tag
        // v.p1 + 2 * (k - v.p1) = tag
        // 2 * k - v.p1 = tag
        std::println("{} is between {} and {}", k, v.p1, tag);
        // return in.known[tag] = (eval_tag(k, in) * 2) - eval_tag(v.p1, in);
      }
    }
    for (const auto &[k, v] : in.from) {
      if (v.from == tag) {
        // k is v.offset from tag
        // k - v.offset = tag
        std::println("{} is {} from {}", k, v.offset, tag);
        // return in.known[tag] = eval_tag(k, in) - v.offset;
      }
    }
    return point_t{};
  }
}
*/
int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  const auto ct_input = parse_input(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);

  write_lp_file(runtime_input.empty() ? ct_input : parse_input(runtime_input));

  std::system(R"(lp_solve day7.lp | grep -E '^(SHOVEL|X)_[xy]\b')");
}
