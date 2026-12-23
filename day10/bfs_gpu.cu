#include "bfs_gpu.hpp"

#include <cstddef>
#include <thrust/binary_search.h>
#include <thrust/device_vector.h>
#include <thrust/distance.h>
#include <thrust/for_each.h>
#include <thrust/host_vector.h>
#include <thrust/iterator/counting_iterator.h>
#include <thrust/merge.h>
#include <thrust/set_operations.h>
#include <thrust/sort.h>
#include <thrust/unique.h>

constexpr int MAX_ROBOTS = 12;

struct state_t {
  uint16_t pos[MAX_ROBOTS]{};

  __host__ __device__ bool operator==(const state_t &other) const {
    for (int i = 0; i < MAX_ROBOTS; ++i) {
      if (pos[i] != other.pos[i])
        return false;
    }
    return true;
  }

  __host__ __device__ bool operator<(const state_t &other) const {
    for (int i = 0; i < MAX_ROBOTS; ++i) {
      if (pos[i] != other.pos[i])
        return pos[i] < other.pos[i];
    }
    return false;
  }
};

int bfs_2_gpu(const std::vector<uint16_t> &next_cell_flat, int num_cells,
              int num_robots, const std::vector<uint16_t> &start_pos,
              const std::vector<uint16_t> &goal_pos) {
  state_t start{}, goal{};
  for (int i = 0; i < num_robots; ++i) {
    start.pos[i] = start_pos[i];
    goal.pos[i] = goal_pos[i];
  }

  if (start == goal)
    return 0;

  // Copy flat next_cell lookup table to GPU
  // Indexing: d_next_cell[dir * num_cells + cell_id]
  thrust::device_vector<uint16_t> d_next_cell = next_cell_flat;
  const uint16_t *next_ptr = thrust::raw_pointer_cast(d_next_cell.data());

  thrust::device_vector<state_t> frontier(1, start);
  const state_t *frontier_ptr = thrust::raw_pointer_cast(frontier.data());
  thrust::device_vector<state_t> visited(1, start);
  thrust::device_vector<state_t> candidates;
  thrust::device_vector<state_t> next_frontier;
  thrust::device_vector<state_t> tmp_visited;

  int depth = 0;

  while (!frontier.empty()) {
    ++depth;

    // Parallel generate every new possible new state from the current states
    // (move every state in every direction)
    candidates.resize(frontier.size() * 4);
    thrust::transform(
        thrust::counting_iterator<std::size_t>(0),
        thrust::counting_iterator<std::size_t>(frontier.size() * 4),
        candidates.begin(),
        [next_ptr, frontier_ptr, num_robots,
         num_cells] __device__(std::size_t i) {
          state_t next = frontier_ptr[i / 4];
          std::size_t d = i % 4;

          // For each robot
          for (int r = 0; r < num_robots; r++) {
            next.pos[r] = next_ptr[d * num_cells + next.pos[r]];
          }
          return next;
        });

    // Delete duplicate candiddates
    thrust::sort(candidates.begin(), candidates.end());
    auto it = thrust::unique(candidates.begin(), candidates.end());
    candidates.erase(it, candidates.end());

    // find all unvisited candidates (set_difference with visited)
    next_frontier.reserve(candidates.size());
    thrust::sort(visited.begin(), visited.end());
    auto end_it = thrust::set_difference(candidates.begin(), candidates.end(),
                                         visited.begin(), visited.end(),
                                         next_frontier.begin());
    next_frontier.erase(end_it, next_frontier.end());

    // Search for goal in next frontier
    if (thrust::binary_search(next_frontier.begin(), next_frontier.end(),
                              goal)) {
      return depth;
    }

    // merge visited and next frontier into tmp_visited and then swap to
    // visiteds
    tmp_visited.reserve(visited.size() + next_frontier.size());
    thrust::merge(visited.begin(), visited.end(), next_frontier.begin(),
                  next_frontier.end(), tmp_visited.begin());
    thrust::swap(visited, tmp_visited);

    // swap frontier and next frontier
    thrust::swap(frontier, next_frontier);
    frontier_ptr = thrust::raw_pointer_cast(frontier.data());
  }

  return -1;
}
