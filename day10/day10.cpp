#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <execution>
#include <iostream>
#include <iterator>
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
#include <utility>
#include <vector>

#include "grid.h"
#include "input.h"
#include "reflect_print.h"
#include "string_utils.h"
#include "timer.h"

#include <ctre.hpp>

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day10/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

struct point_t {
  int x{}, y{};
  point_t() = default;
  point_t(std::size_t _x, std::size_t _y) {
    x = static_cast<int>(_x);
    y = static_cast<int>(_y);
  }
  auto operator<=>(const point_t &) const = default;
};

template <> struct std::hash<point_t> {
  std::size_t operator()(const point_t &p) const noexcept {
    return (static_cast<std::size_t>(static_cast<uint32_t>(p.x)) << 32) |
           static_cast<uint32_t>(p.y);
  }
};

struct input_t {
  std::unordered_map<point_t, std::vector<point_t>> adj;
  std::vector<point_t> robots;
  std::vector<point_t> shelters;
};

auto parse_input(const std::string_view sv) {
  std::vector<input_t> ins;
  input_t in;
  std::vector<std::string_view> lines;
  int width = 0;
  InputUtils::for_each_line(sv, [&](const std::string_view line) {
    auto valid_spot = [&](std::vector<std::string_view> ls, int x, int y) {
      return x >= 0 && x <= width && y >= 0 && (std::size_t)y < lines.size() &&
             (ls[y][x] == '.' || ls[y][x] == '@' || ls[y][x] == 'S');
    };

    if (!line.empty()) {
      lines.push_back(line);
      if (!width) {
        width = line.length();
      }
      for (std::size_t i = 0; i < line.length(); i++) {
        if (line[i] == '@') {
          in.robots.emplace_back(i, lines.size() - 1);
        }
        if (line[i] == 'S') {
          in.shelters.emplace_back(i, lines.size() - 1);
        }
        if (valid_spot(lines, i, lines.size() - 1)) {
          if (!in.adj.contains(point_t{i, lines.size() - 1})) {
            in.adj[point_t{i, lines.size() - 1}] = {};
          }
          if (valid_spot(lines, i - 1, lines.size() - 1)) {
            in.adj[point_t{i, lines.size() - 1}].emplace_back(i - 1,
                                                              lines.size() - 1);
          }
          if (valid_spot(lines, i + 1, lines.size() - 1)) {
            in.adj[point_t{i, lines.size() - 1}].emplace_back(i + 1,
                                                              lines.size() - 1);
          }
          if (valid_spot(lines, i, lines.size() - 2)) {
            in.adj[point_t{i, lines.size() - 1}].emplace_back(i,
                                                              lines.size() - 2);

            in.adj[point_t{i, lines.size() - 2}].emplace_back(i,
                                                              lines.size() - 1);
          }
        }
      }
    } else {
      ins.push_back(in);
      in.robots.clear();
      in.shelters.clear();
      in.adj.clear();
      lines.clear();
      width = 0;
    }
  });
  ins.push_back(in);

  // std::println("{:p}", ins[1]);
  return ins;
}

auto bfs(const std::unordered_map<point_t, std::vector<point_t>> &adj,
         const point_t &rob, const point_t &shel) {
  std::queue<std::pair<point_t, int>> q;
  std::set<point_t> v;

  q.push(std::make_pair(rob, 0));

  while (!q.empty()) {
    auto [r, d]{q.front()};
    q.pop();

    v.insert(r);

    if (r == shel) {
      return d;
    }

    for (const auto &nei : adj.at(r)) {
      if (!v.contains(nei)) {
        q.emplace(nei, d + 1);
      }
    }
  }

  return -1;
}

auto p1(const auto &input) {
  return std::ranges::fold_left(
      input, 1ull, [](uint64_t acc_1, const input_t &in) {
        return acc_1 *
               std::ranges::fold_left(
                   std::ranges::iota_view{0,
                                          static_cast<int>(in.robots.size())},
                   0ull, [&](uint64_t acc_2, int i) {
                     return acc_2 + bfs(in.adj, in.robots[i], in.shelters[i]);
                   });
      });
}

constexpr std::size_t MAX_ROBOTS = 12;
struct state_t {
  std::array<uint16_t, MAX_ROBOTS> pos{};
  auto operator==(const state_t &) const -> bool = default;
};

struct StateHash {
  std::size_t operator()(const state_t &s) const noexcept {
    uint64_t a, b, c;
    std::memcpy(&a, &s.pos[0], 8);
    std::memcpy(&b, &s.pos[4], 8);
    std::memcpy(&c, &s.pos[8], 8);
    std::size_t h = a;
    h ^= b + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    h ^= c + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
  }
};

auto bfs_2(const input_t &in) {
  static int board = 1;
  Timer::ScopedTimer _t(std::format("Board {}", board++));
  static constexpr std::array<std::pair<int, int>, 4> dirs{
      {{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};

  // Replace adj with flat lookup
  //
  // Find dimensions
  int max_x = 0, max_y = 0;
  for (const auto &[p, _] : in.adj) {
    max_x = std::max(max_x, p.x);
    max_y = std::max(max_y, p.y);
  }
  const int w = max_x + 1;
  const int h = max_y + 1;
  const int num_cells = w * h;
  const int n = static_cast<int>(in.robots.size());

  // Fill up all walkable positions
  std::vector<uint8_t> walkable(num_cells, 0);
  for (const auto &[p, _] : in.adj) {
    walkable[p.y * w + p.x] = 1;
  }

  // Store possible steps in lookup table
  std::array<std::vector<uint16_t>, 4> next_cell;
  for (int d = 0; d < 4; ++d) {
    next_cell[d].resize(num_cells);
    auto [dx, dy] = dirs[d];
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        int id = y * w + x;
        int nx = x + dx, ny = y + dy;
        next_cell[d][id] =
            (nx >= 0 && nx < w && ny >= 0 && ny < h && walkable[ny * w + nx])
                ? static_cast<uint16_t>(ny * w + nx)
                : static_cast<uint16_t>(id);
      }
    }
  }

  std::queue<std::pair<state_t, int>> q;
  std::unordered_set<state_t, StateHash> v;
  v.reserve(1 << 20);

  // Calculate start and end states
  state_t start{}, goal{};
  for (int i = 0; i < n; ++i) {
    start.pos[i] = static_cast<uint16_t>(in.robots[i].y * w + in.robots[i].x);
    goal.pos[i] =
        static_cast<uint16_t>(in.shelters[i].y * w + in.shelters[i].x);
  }

  q.emplace(start, 0);
  v.insert(start);

  q.push(std::make_pair(start, 0));
  v.insert(start);

  while (!q.empty()) {
    auto [state, d]{q.front()};
    q.pop();

    if (state == goal) {
      return d;
    }

    // Check each direction
    for (int dir = 0; dir < 4; ++dir) {
      state_t next = state;
      bool changed = false;
      // For each robot, check its next pos in that direction
      for (int i = 0; i < n; ++i) {
        uint16_t nc = next_cell[dir][state.pos[i]];
        changed |= (nc != state.pos[i]);
        next.pos[i] = nc;
      }
      // If a robot moved and this position has not been seen before
      // push new state to queue
      if (changed && v.insert(next).second) {
        q.emplace(next, d + 1);
      }
    }
  }
  return -1;
}

auto p2(const auto &input) {
  return std::transform_reduce(input.begin(), input.end(), 1ull,
                               std::multiplies<>{}, [](const input_t &in) {
                                 auto v = bfs_2(in);
                                 std::println("v: {}", v);
                                 return v;
                               });
}

auto solve(auto &input) { return std::pair{p1(input), p2(input)}; }

int main(int argc, char **argv) {
  Timer::ScopedTimer timer("Day2");

  auto ct_input = parse_input(input_sv);
  std::string runtime_input = InputUtils::read_runtime_override(argc, argv);
  auto in = runtime_input.empty() ? ct_input : parse_input(runtime_input);
  const auto [p1, p2]{solve(in)};

  std::println("Part 1: {}", p1);
  std::println("Part 2: {}", p2);
}

/*
[Timer] Board 1 (Global): 2.292 min
v: 25
[Timer] Board 2 (Global): 115.529 ms
v: 29
[Timer] Board 3 (Global): 531.038 ms
v: 78
[Timer] Board 4 (Global): 6.582 s
v: 32
[Timer] Board 5 (Global): 215.846 ms
v: 441
Part 1: 31473598464
Part 2: 798033600
[Timer] Day2 (Global): 2.416 min
*/
