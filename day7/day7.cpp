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
#include "lp_data/HConst.h"
#include "reflect_print.h"
#include "string_utils.h"
#include "timer.h"

#include "Highs.h"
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
      } else if (auto [whole, target, dx, dy, origin] = ctre::match<
                     R"((\w+) is \+?([\-]?\d+),\+?([\-]?\d+) from (\w+))">(
                     line)) {
        in.from.push_back(std::make_pair(
            target.to_string(),
            from_t{dx.to_number(), dy.to_number(), origin.to_string()}));
      } else if (auto [whole, target, first, second] =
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

void add_row(Highs &highs, double lower, double upper,
             std::initializer_list<std::pair<HighsInt, double>> terms) {
  std::vector<HighsInt> idx;
  std::vector<double> vals;
  idx.reserve(terms.size());
  vals.reserve(terms.size());
  for (auto [col, coeff] : terms) {
    idx.push_back(col);
    vals.push_back(coeff);
  }
  highs.addRow(lower, upper, static_cast<HighsInt>(idx.size()), idx.data(),
               vals.data());
}

auto solve(const input_t &input) {

  Highs highs;
  highs.setOptionValue("output_flag", false);
  highs.setOptionValue("threads", 1);
  const double inf = kHighsInf;

  auto get_var = [&](std::string nam) {
    static std::map<std::string, int> names;
    static int next_v = 0;
    if (!names.contains(nam)) {
      names[nam] = next_v++;
      highs.addVar(-inf, inf);
    }
    return names[nam];
  };

  // Known
  for (const auto &[name, p] : input.known) {
    add_row(highs, p.x, p.x, {{get_var(name + "_x"), 1}});
    add_row(highs, p.y, p.y, {{get_var(name + "_y"), 1}});
  }

  // from
  for (const auto &[name, from] : input.from) {
    add_row(highs, from.offset.x, from.offset.x,
            {{get_var(name + "_x"), 1}, {get_var(from.from + "_x"), -1}});
    add_row(highs, from.offset.y, from.offset.y,
            {{get_var(name + "_y"), 1}, {get_var(from.from + "_y"), -1}});
  }

  // between
  for (const auto &[name, between] : input.between) {
    add_row(highs, 0, 0,
            {{get_var(between.p1 + "_x"), 1},
             {get_var(between.p2 + "_x"), 1},
             {get_var(name + "_x"), -2}});
    add_row(highs, 0, 0,
            {{get_var(between.p1 + "_y"), 1},
             {get_var(between.p2 + "_y"), 1},
             {get_var(name + "_y"), -2}});
  }

  highs.run();

  if (highs.getModelStatus() == HighsModelStatus::kOptimal) {
    auto vals = highs.getSolution().col_value;
    return std::pair{
        std::format("{},{}", vals[get_var("SHOVEL_x")],
                    vals[get_var("SHOVEL_y")]),
        std::format("{},{}", vals[get_var("X_x")], vals[get_var("X_y")])};
  }
  return std::pair{std::string{"0,0"}, std::string{"0,0"}};
}

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  const auto ct_input = parse_input(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);

  auto [p1, p2]{
      solve(runtime_input.empty() ? ct_input : parse_input(runtime_input))};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}
