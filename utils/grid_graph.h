#ifndef GRID_GRAPH_H
#define GRID_GRAPH_H
#include <iterator>
#include <limits>
#include <optional>
#include <queue>
#include <ranges>
#include <span>
#include <utility>

#include "grid.h"

namespace Grid {

template <typename T, typename Pred>
constexpr std::optional<std::vector<std::size_t>>
bfs_path(const Grid<T> &grid, std::size_t start, std::size_t end, Pred can_step,
         bool diagonal = false) {
  std::vector<std::size_t> q;
  q.reserve(grid.rows * grid.cols);
  q.push_back(start);
  std::size_t head{0};

  // Keep parent array
  // Keeps track of visited and allows path reconstruction
  constexpr auto NPOS = std::numeric_limits<std::size_t>::max();
  std::vector<std::size_t> parent(grid.data.size(), NPOS);

  parent[start] = start;

  std::span<const int> offsets = diagonal
                                     ? std::span<const int>(grid.offsets_8)
                                     : std::span<const int>(grid.offsets_4);

  // BFS Loop
  bool found = false;
  while (head < q.size()) {
    std::size_t curr = q[head++];

    if (curr == end) {
      found = true;
      break;
    }

    for (int off : offsets) {
      std::size_t n_idx = curr + off;

      // Check if already visited
      if (parent[n_idx] != NPOS)
        continue;

      // Check if can step
      if (!can_step(grid, curr, n_idx))
        continue;

      // Mark parent and enqueue
      parent[n_idx] = curr;
      q.push_back(n_idx);
    }
  }
  if (!found)
    return std::nullopt;

  // Reconstruct path
  std::vector<std::size_t> path;
  std::size_t curr = end;
  while (curr != start) {
    path.push_back(curr);
    curr = parent[curr];
  }
  path.push_back(start);
  std::ranges::reverse(path);
  return path;
}

// Generic flood fill
template <typename T, typename Pred>
constexpr std::vector<int> bfs_map(const Grid<T> &grid, std::size_t start,
                                   Pred can_step, bool diagonal = false) {
  std::vector<std::size_t> q;
  q.reserve(grid.rows * grid.cols);
  q.push_back(start);

  std::size_t head{0};

  std::vector<int> dist(grid.data.size(), -1);
  dist[start] = 0;

  std::span<const int> offsets = diagonal
                                     ? std::span<const int>(grid.offsets_8)
                                     : std::span<const int>(grid.offsets_4);

  // BFS Loop
  while (head < q.size()) {
    std::size_t curr = q[head++];

    for (int off : offsets) {
      std::size_t n_idx = curr + off;

      // Check if already visited
      if (dist[n_idx] != -1)
        continue;

      // Check if can step
      if (!can_step(grid, curr, n_idx))
        continue;

      // Mark seen and enqueue
      dist[n_idx] = dist[curr] + 1;
      q.push_back(n_idx);
    }
  }
  return dist;
}

template <typename T, typename CostFn>
constexpr std::vector<int> dijkstra_map(const Grid<T> &grid, std::size_t start,
                                        CostFn step_cost,
                                        bool diagonal = false) {
  constexpr int INF = std::numeric_limits<int>::max();
  std::vector<int> dist(grid.data.size(), INF);
  dist[start] = 0;

  using State = std::pair<int, std::size_t>; // {cost, idx}
  std::priority_queue<State, std::vector<State>, std::greater<>> pq;
  pq.emplace(0, start);

  std::span<const int> offsets = diagonal
                                     ? std::span<const int>(grid.offsets_8)
                                     : std::span<const int>(grid.offsets_4);

  while (!pq.empty()) {
    auto [d, curr] = pq.top();
    pq.pop();

    if (d > dist[curr])
      continue;

    for (int off : offsets) {
      std::size_t n_idx = curr + off;
      int w = step_cost(grid, curr, n_idx); // Return < 0 if impassable
      if (w < 0)
        continue;

      if (dist[curr] + w < dist[n_idx]) {
        dist[n_idx] = dist[curr] + w;
        pq.emplace(dist[n_idx], n_idx);
      }
    }
  }
  return dist;
}

} // namespace Grid

#endif // GRID_GRAPH_H
