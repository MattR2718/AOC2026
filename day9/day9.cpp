#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <execution>
#include <iostream>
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

#include "grid.h"
#include "input.h"
#include "reflect_print.h"
#include "string_utils.h"
#include "timer.h"

#include <ctre.hpp>

#include "cadical.hpp"

// Embed input at compile time
constexpr const char input[] = {
#embed "../inputs/day9/input.txt"
    , '\0'};
constexpr std::string_view input_sv{input, sizeof(input) - 1};

auto parse_input(const std::string_view sv) {
  Grid::Grid<char> in;
  in.padding = 1;
  in.border_value = 'O';

  InputUtils::for_each_line(sv, [&in](const std::string_view line) {
    if (!line.empty()) {
      in.add_row(line);
    }
  });
  in.finish();
  // in.print();
  return in;
}

const int top = 0b0001;
const int right = 0b0010;
const int bottom = 0b0100;
const int left = 0b1000;

auto calc_grid_cost(auto &input) {

  auto cell_value = [&](auto rc) {
    auto [r, c]{rc};
    auto weight = [&]() -> std::size_t {
      switch (input(r, c)) {
      case '|':
        return 2;
      case '-':
        return 3;
      case 'F':
        return 5;
      case '7':
        return 7;
      case 'L':
        return 11;
      case 'J':
        return 13;
      default:
        return 0;
      }
    }();
    int v = (1 + r + 1000 * c) * weight;
    // std::println("r:{}, c:{}, ch:{}, v:{}", r, c, input(r, c), v);
    return v;
  };

  return std::ranges::fold_left(
      std::views::cartesian_product(std::views::iota(0uz, input.rows),
                                    std::views::iota(0uz, input.cols)) |
          std::views::transform(cell_value),
      0uz, std::plus<>{});
}

auto p1(auto &input) {
  bool changes_made = false;

  auto get_char = [&](int v) {
    switch (v) {
    case top | bottom:
      return '|';
    case left | right:
      return '-';
    case bottom | right:
      return 'F';
    case bottom | left:
      return '7';
    case top | right:
      return 'L';
    case top | left:
      return 'J';
    default:
      return '.';
    }
  };

  auto handle_idx = [&](auto rc) {
    auto [r, c]{rc};
    if (input(r, c) != '.') {
      return input(r, c);
    }

    int val = 0, blocked = 0;

    char t = input(r - 1, c);
    if (t == '|' || t == 'F' || t == '7') {
      val |= top;
    } else if (t != '.') {
      blocked |= top;
    }

    char b = input(r + 1, c);
    if (b == '|' || b == 'L' || b == 'J') {
      val |= bottom;
    } else if (b != '.') {
      blocked |= bottom;
    }

    char l = input(r, c - 1);
    if (l == '-' || l == 'F' || l == 'L') {
      val |= left;
    } else if (l != '.') {
      blocked |= left;
    }

    char ri = input(r, c + 1);
    if (ri == '-' || ri == '7' || ri == 'J') {
      val |= right;
    } else if (ri != '.') {
      blocked |= right;
    }

    char ch = get_char(val);

    // Char couldnt give a value based on inputted pipes
    // need to check if obstacles force a pipe
    // blockages so unblocked spaces appear as inputting pipes
    if (ch == '.') {
      ch = get_char(~blocked & 0b1111);
    }

    if (ch != '.') {
      changes_made = true;
    }
    return ch;
  };

  do {
    changes_made = false;

    for (auto [r, c] :
         std::views::cartesian_product(std::views::iota(0uz, input.rows),
                                       std::views::iota(0uz, input.cols))) {
      input(r, c) = handle_idx(std::pair{r, c});
    }

    // input.print();

  } while (changes_made);

  // input.print();

  return calc_grid_cost(input);
}

struct point_t {
  uint64_t r, c;
  auto operator<=>(const point_t &) const = default;
};

auto generate_graph(const Grid::Grid<char> &in) {
  std::map<point_t, uint8_t> adj;
  for (auto [r, c] : std::views::cartesian_product(
           std::views::iota(0uz, in.rows), std::views::iota(0uz, in.cols))) {
    point_t p{r, c};

    if (in(r - 1, c) == '.' || in(r - 1, c) == '|' || in(r - 1, c) == '7' ||
        in(r - 1, c) == 'F') {
      adj[p] |= top;
    }

    if (in(r + 1, c) == '.' || in(r + 1, c) == '|' || in(r + 1, c) == 'L' ||
        in(r + 1, c) == 'J') {
      adj[p] |= bottom;
    }

    if (in(r, c - 1) == '.' || in(r, c - 1) == '-' || in(r, c - 1) == 'F' ||
        in(r, c - 1) == 'L') {
      adj[p] |= left;
    }

    if (in(r, c + 1) == '.' || in(r, c + 1) == '-' || in(r, c + 1) == '7' ||
        in(r, c + 1) == 'J') {
      adj[p] |= right;
    }
  }
  return adj;
}

struct edge_t {
  uint64_t u, v;

  auto operator<=>(const edge_t &) const = default;
  edge_t rev() const { return edge_t{v, u}; }
};

auto p2(Grid::Grid<char> &input) {
  auto adj = generate_graph(input);
  /*
    CaDiCaL::Solver solver;
    solver.configure("sat");

    // Clause 1: x1 OR x2
    solver.add(1);
    solver.add(2);
    solver.add(0);

    // Clause 2: NOT x1 OR x3
    solver.add(-1);
    solver.add(3);
    solver.add(0);

    // Clause 3: NOT x2 OR NOT x3
    solver.add(-2);
    solver.add(-3);
    solver.add(0);

    // Returns 10 for SAT, 20 for UNSAT
    int res = solver.solve();
    if (res == 10) {
      std::cout << "SAT!\n";
      for (int v = 1; v <= 3; ++v) {
        std::cout << "x" << v << " = " << (solver.val(v) > 0 ? "true" : "false")
                  << "\n";
      }
    } else if (res == 20) {
      std::cout << "UNSAT\n";
    } else {
      std::cout << "Unknown result: " << res << "\n";
    }
    */

  // Map from a point to an edge index u
  auto point_to_edge_start = [&](point_t p) { return p.r * input.cols + p.c; };

  // map from an edge {u, v} to its decision variable
  std::map<edge_t, int> edge_to_dec_var;

  // Generate new, unique decision variable
  auto new_var = []() {
    static int _next_var = 1;
    return _next_var++;
  };

  // Get a variable
  // Check for both {u, v} and {v, u} since undirected
  auto get_var = [&](const edge_t e) {
    if (edge_to_dec_var.contains(e)) {
      return edge_to_dec_var[e];
    } else if (edge_to_dec_var.contains(e.rev())) {
      return edge_to_dec_var[e.rev()];
    } else {
      return 0;
    }
  };

  auto rc_to_edge_start = [&](uint64_t r, uint64_t c) {
    return point_to_edge_start(point_t{r, c});
  };

  auto add_edge = [&](uint64_t r, uint64_t c, int dir) {
    if ((dir & top) && r > 0 &&
        (input(r - 1, c) == '.' || input(r - 1, c) == '|' ||
         input(r - 1, c) == '7' || input(r - 1, c) == 'F')) {
      auto e = edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r - 1, c)};
      if (!get_var(e)) {
        edge_to_dec_var[e] = new_var();
      }
    }

    if ((dir & bottom) && r < (input.rows - 1) &&
        (input(r + 1, c) == '.' || input(r + 1, c) == '|' ||
         input(r + 1, c) == 'L' || input(r + 1, c) == 'J')) {
      auto e = edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r + 1, c)};
      if (!get_var(e)) {
        edge_to_dec_var[e] = new_var();
      }
    }

    if ((dir & right) && c < (input.cols - 1) &&
        (input(r, c + 1) == '.' || input(r, c + 1) == '-' ||
         input(r, c + 1) == '7' || input(r, c + 1) == 'J')) {
      auto e = edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r, c + 1)};
      if (!get_var(e)) {
        edge_to_dec_var[e] = new_var();
      }
    }

    if ((dir & left) && c > 0 &&
        (input(r, c - 1) == '.' || input(r, c - 1) == '-' ||
         input(r, c - 1) == 'L' || input(r, c - 1) == 'F')) {
      auto e = edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r, c - 1)};
      if (!get_var(e)) {
        edge_to_dec_var[e] = new_var();
      }
    }
  };

  for (std::size_t r = 0; r < input.rows; ++r) {
    for (std::size_t c = 0; c < input.cols; ++c) {
      switch (input(r, c)) {
      case '.': {
        add_edge(r, c, top | right | bottom | left);
        break;
      }
      case '|': {
        add_edge(r, c, top | bottom);
        break;
      }
      case '-': {
        add_edge(r, c, right | left);
        break;
      }
      case 'F': {
        add_edge(r, c, right | bottom);
        break;
      }
      case '7': {
        add_edge(r, c, bottom | left);
        break;
      }
      case 'L': {
        add_edge(r, c, top | right);
        break;
      }
      case 'J': {
        add_edge(r, c, top | left);
        break;
      }
      case '#': {
        break;
      }
      default: {
        assert(false);
        break;
      }
      }
    }
  }

  auto get_edges = [&](uint64_t r, uint64_t c) {
    std::vector<int> edges;
    if (int idx = get_var(
            edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r - 1, c)})) {
      edges.push_back(idx);
    }
    if (int idx = get_var(
            edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r + 1, c)})) {
      edges.push_back(idx);
    }
    if (int idx = get_var(
            edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r, c - 1)})) {
      edges.push_back(idx);
    }
    if (int idx = get_var(
            edge_t{rc_to_edge_start(r, c), rc_to_edge_start(r, c + 1)})) {
      edges.push_back(idx);
    }
    return edges;
  };

  CaDiCaL::Solver solver;
  solver.configure("sat");

  for (std::size_t r = 0; r < input.rows; ++r) {
    for (std::size_t c = 0; c < input.cols; ++c) {
      if (input(r, c) == '#') {
        continue;
      }
      auto edges = get_edges(r, c);
      switch (edges.size()) {
      case 2: {
        // 2 edges in/out of vertex -> both edges have to be chosen -> true;
        solver.clause(edges[0]);
        solver.clause(edges[1]);
        break;
      }
      case 3: {
        // Force at least 2 to be true
        solver.clause(edges[0], edges[1]);
        solver.clause(edges[0], edges[2]);
        solver.clause(edges[1], edges[2]);

        // Not all three
        solver.clause(-1 * edges[0], -1 * edges[1], -1 * edges[2]);
        break;
      }
      case 4: {
        auto a = edges[0], b = edges[1], c = edges[2], d = edges[3];

        solver.clause(a, b, c);
        solver.clause(a, b, d);
        solver.clause(a, c, d);
        solver.clause(b, c, d);

        solver.clause(-1 * a, -1 * b, -1 * c);
        solver.clause(-1 * a, -1 * b, -1 * d);
        solver.clause(-1 * a, -1 * c, -1 * d);
        solver.clause(-1 * b, -1 * c, -1 * d);

        break;
      }
      default: {
        assert(false && "Edges.size() != 2, 3, 4");
        break;
      }
      }
    }
  }

  int res = solver.solve();

  auto get_cycles = [&]() {
    std::size_t total_nodes = input.rows * input.cols;
    std::vector<std::vector<std::pair<int, int>>> adj(total_nodes);

    for (const auto &[edge, var] : edge_to_dec_var) {
      if (solver.val(var) > 0) {
        adj[edge.u].push_back({edge.v, var});
        adj[edge.v].push_back({edge.u, var});
      }
    }

    std::vector<bool> visited(total_nodes, false);
    std::vector<std::vector<int>> cycles;

    for (std::size_t start = 0; start < total_nodes; ++start) {
      if (visited[start] || adj[start].empty()) {
        continue;
      }

      std::vector<int> cycle_vars;
      int curr = static_cast<int>(start);
      int prev = -1;

      while (!visited[curr]) {
        visited[curr] = true;
        // pick the neighbor it just came from
        for (auto [next, var] : adj[curr]) {
          if (next != prev) {
            cycle_vars.push_back(var * -1);
            prev = curr;
            curr = next;
            break;
          }
        }
      }

      cycles.push_back(std::move(cycle_vars));
    }

    return cycles;
  };

  std::vector<std::vector<int>> cycles{};
  while (res == 10) {
    cycles = get_cycles();
    std::println("Cycles: {}", cycles.size());
    if (cycles.size() == 1) {
      break;
    }
    for (auto cyc : cycles) {
      solver.clause(cyc.data(), cyc.size());
    }
    res = solver.solve();
  }

  if (res == 10) {
    std::println("SAT!");
  } else if (res == 20) {
    std::println("UNSAT :(");
  } else {
    std::println("Unknown: {}", res);
  }

  auto &cycle = cycles[0];

  // SAT var to edge
  std::vector<edge_t> var_to_edge(edge_to_dec_var.size() + 1);
  for (const auto &[e, v] : edge_to_dec_var) {
    var_to_edge[v] = e;
  }

  auto get_dir = [&](std::size_t from, std::size_t to) {
    int r1 = static_cast<int>(from / input.cols),
        c1 = static_cast<int>(from % input.cols);
    int r2 = static_cast<int>(to / input.cols),
        c2 = static_cast<int>(to % input.cols);
    if (r2 == r1 - 1)
      return top;
    if (r2 == r1 + 1)
      return bottom;
    if (c2 == c1 - 1)
      return left;
    if (c2 == c1 + 1)
      return right;
    return 0;
  };

  for (std::size_t j = 0; j < cycle.size(); ++j) {
    std::size_t i = (j + cycle.size() - 1) % cycle.size();
    edge_t e1 = var_to_edge[-cycle[i]];
    edge_t e2 = var_to_edge[-cycle[j]];

    // Find the shared vertex (curr) and the two other endpoints (prev, next)
    std::size_t curr, prev, next;
    if (e1.u == e2.u) {
      curr = e1.u;
      prev = e1.v;
      next = e2.v;
    } else if (e1.u == e2.v) {
      curr = e1.u;
      prev = e1.v;
      next = e2.u;
    } else if (e1.v == e2.u) {
      curr = e1.v;
      prev = e1.u;
      next = e2.v;
    } else {
      curr = e1.v;
      prev = e1.u;
      next = e2.u;
    }

    int mask = get_dir(curr, prev) | get_dir(curr, next);
    std::size_t r = curr / input.cols;
    std::size_t c = curr % input.cols;

    switch (mask) {
    case top | bottom:
      input(r, c) = '|';
      break;
    case left | right:
      input(r, c) = '-';
      break;
    case bottom | right:
      input(r, c) = 'F';
      break;
    case bottom | left:
      input(r, c) = '7';
      break;
    case top | right:
      input(r, c) = 'L';
      break;
    case top | left:
      input(r, c) = 'J';
      break;
    default:
      assert(false);
    }
  }

  return calc_grid_cost(input);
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
