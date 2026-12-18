#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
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
#embed "../inputs/day11/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

enum cond_t { LT, GT, NO_COND };

enum op_t { ACC_P_X, X_M_ACC, ERR };

struct instr_t {
  op_t op = ERR;
  int64_t x = 0;
  cond_t cond = NO_COND;
  int64_t cond_v = 0;
};

auto parse_input(const std::string_view sv) {
  std::vector<instr_t> in;

  InputUtils::for_each_line(sv, [&in](const std::string_view line) {
    if (!line.empty()) {

      if (auto [whole, val, sign, cond_val] = ctre::match<
              R"(acc = acc \+ ([\-]?\d+) if acc ([<>]) ([\-]?\d+))">(line)) {
        in.emplace_back(ACC_P_X, val.to_number<int64_t>(),
                        (sign.to_view() == "<" ? LT : GT),
                        cond_val.to_number<int64_t>());
      } else if (auto [whole, val] =
                     ctre::match<R"(acc = acc \+ ([\-]?\d+))">(line)) {
        in.emplace_back(ACC_P_X, val.to_number<int64_t>());
      } else if (auto [whole, val, sign, cond_val] = ctre::match<
                     R"(acc = ([\-]?\d+) - acc if acc ([<>]) ([\-]?\d+))">(
                     line)) {
        in.emplace_back(X_M_ACC, val.to_number<int64_t>(),
                        (sign.to_view() == "<" ? LT : GT),
                        cond_val.to_number<int64_t>());
      } else if (auto [whole, val] =
                     ctre::match<R"(acc = ([\-]?\d+) - acc)">(line)) {
        in.emplace_back(X_M_ACC, val.to_number<int64_t>());
      }
    }
  });
  std::println("{:p}", in);
  return in;
}

auto p1(const auto &input, int64_t acc = 2026ll) {

  return std::ranges::fold_left(input, acc, [](auto v, const instr_t instr) {
    std::println("acc: {}, instr: {:p}", v, instr);
    switch (instr.cond) {
    case LT: {
      if (v >= instr.cond_v) {
        return v;
      }
      break;
    }
    case GT: {
      if (v <= instr.cond_v) {
        return v;
      }
      break;
    }
    default: {
      break;
    }
    }

    if (instr.op == ACC_P_X) {
      return v + instr.x;
    } else {
      return instr.x - v;
    }

    return v;
  });
}

auto search_(int64_t acc, const auto &input, int instr_idx,
             std::set<int64_t> &starts) {
  if (instr_idx == -1) {
    starts.emplace(acc);
    return;
  }

  const auto &instr = input[instr_idx];

  switch (instr.cond) {
  case LT: {
    search_(acc, input, instr_idx - 1, starts);
    break;
  }
  case GT: {
    search_(acc, input, instr_idx - 1, starts);
    break;
  }
  default:
    break;
  }

  if (instr.op == ACC_P_X) {
    search_(acc - instr.x, input, instr_idx - 1, starts);
  } else {
    search_(instr.x - acc, input, instr_idx - 1, starts);
  }
}

auto p2(const auto &input) {
  std::println("PART 2!");
  std::set<int64_t> starts{};

  // search_(2026ll, input, static_cast<int>(input.size() - 1), starts);

  std::stack<std::pair<int64_t, int>> q;
  q.emplace(2026ll, static_cast<int>(input.size()) - 1);

  int prev_idx = 100000000;
  std::vector<int64_t> curr_layer = {};
  int i = 0;

  while (!q.empty()) {
    // std::println("{}", q.size());

    auto [acc, idx] = q.top();
    q.pop();

    curr_layer.push_back(acc);
    assert(idx <= prev_idx && "IDX IS GREATER THAN PREV_IDX");
    if (idx < prev_idx) {
      std::println("layer {}: {} \t\t {}", i++, curr_layer, starts);
      curr_layer.clear();
      // std::println("instruction idx: {}, q length: {}", idx, q.size());
      prev_idx = idx;
    }

    if (idx == -1) {
      starts.emplace(acc);
      continue;
    }

    const auto &instr = input[idx];

    switch (instr.cond) {
    case LT: {
      q.emplace(acc, idx - 1);
      break;
    }
    case GT: {
      q.emplace(acc, idx - 1);
      break;
    }
    default:
      break;
    }

    if (instr.op == ACC_P_X) {
      q.emplace(acc - instr.x, idx - 1);
    } else {
      q.emplace(instr.x - acc, idx - 1);
    }
  }

  std::println("{:p}", starts);

  return starts.size();

  //  return std::ranges::fold_left(starts, 0, [&](auto acc, const auto val) {
  //    return p1(input, val) == 2026 ? acc + 1 : acc;
  //  });
}

auto solve(const auto &input) { return std::pair{p1(input), p2(input)}; }

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  const auto ct_input = parse_input(input_sv);

  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);
  const auto [p1, p2]{
      solve(runtime_input.empty() ? ct_input : parse_input(runtime_input))};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}

// 3968426065435 too high
