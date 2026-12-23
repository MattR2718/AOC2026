#pragma once
#include <cstdint>
#include <vector>

int bfs_2_gpu(const std::vector<uint16_t>& next_cell_flat,
              int num_cells,
              int num_robots,
              const std::vector<uint16_t>& start_pos,
              const std::vector<uint16_t>& goal_pos);
