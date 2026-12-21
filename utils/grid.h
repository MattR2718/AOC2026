#ifndef GRID_H
#define GRID_H

#include <algorithm>
#include <numeric>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <vector>

namespace Grid {

template <typename T> struct Grid {
  std::size_t rows = 0;
  std::size_t cols = 0;
  std::size_t padding = 1;
  std::size_t stride = 0; // Physical width = cols + (2 * padding)

  std::vector<T> data;

  // Pre-calculated offsets for 1D navigation
  std::array<int, 8> offsets_8;
  std::array<int, 4> offsets_4;

  T border_value;

  constexpr Grid() = default;

  constexpr Grid(std::size_t r, std::size_t c, std::size_t pad = 1,
                 T fill_val = T{}, T border_val = T{})
      : rows(r), cols(c), padding(pad), stride(c + 2 * pad),
        border_value(border_val) {
    data.assign((r + 2 * pad) * stride, border_val);

    // Fill the inner area
    for (size_t i = 0; i < r; ++i) {
      std::fill_n(row_begin(i), c, fill_val);
    }
    init_offsets();
  }

  template <typename Row>
    requires std::convertible_to<Row, std::string_view>
  constexpr Grid(std::span<const Row> lines, std::size_t pad = 1,
                 T border_val = T{})
      : padding(pad), border_value(border_val) {
    if (lines.empty())
      return;
    rows = lines.size();
    cols = std::string_view(lines[0]).size();
    stride = cols + 2 * padding;

    data.assign((rows + 2 * padding) * stride, border_val);

    for (size_t i = 0; i < rows; ++i) {
      std::string_view row_sv = lines[i];
      for (size_t j = 0; j < cols; ++j) {
        operator()(i, j) = static_cast<T>(row_sv[j]);
      }
    }
    init_offsets();
  }

  template <typename Func>
    requires std::invocable<Func, char>
  constexpr Grid(const std::vector<std::string_view> &lines, Func &&transform,
                 std::size_t pad = 1, T border_val = T{})
      : padding(pad), border_value(border_val) {
    if (lines.empty())
      return;
    rows = lines.size();
    cols = lines[0].size();
    stride = cols + 2 * padding;

    // Fill entire grid with border value first
    data.assign((rows + 2 * padding) * stride, border_val);

    // Copy input data into the center using the transformer
    for (size_t i = 0; i < rows; ++i) {
      for (size_t j = 0; j < cols; ++j) {
        // Apply the transform function
        operator()(i, j) = static_cast<T>(transform(lines[i][j]));
      }
    }
    init_offsets();
  }

  constexpr void init_offsets() {
    int s = static_cast<int>(stride);
    offsets_8 = {-s - 1, -s, -s + 1, -1, 1, s - 1, s, s + 1};
    offsets_4 = {-s, -1, 1, s};
  }

  // Add a row to bottom of grid
  // Sorts out top padding and calculating widths on first addition
  // Call finish to add bottom padding
  constexpr void add_row(std::string_view line) {
    if (rows == 0) {
      cols = line.size();
      stride = cols + 2 * padding;
      // Top border
      data.insert(data.end(), padding * stride, border_value);
    }

    // Left border
    data.insert(data.end(), padding, border_value);
    // Row content
    for (char c : line) {
      data.push_back(static_cast<T>(c));
    }
    // Right border
    data.insert(data.end(), padding, border_value);

    ++rows;
  }

  // Add bottom padding to finish add_row loop
  constexpr void finish() {
    data.insert(data.end(), padding * stride, border_value);
    init_offsets();
  }

  // Accessors

  // 2D Access
  // (0, 0) is top of active content
  // Access (row, column)
  constexpr T &operator()(std::size_t r, std::size_t c) {
    return data[(r + padding) * stride + (c + padding)];
  }
  constexpr const T &operator()(std::size_t r, std::size_t c) const {
    return data[(r + padding) * stride + (c + padding)];
  }

  // 1D Raw Access
  constexpr T &operator[](std::size_t idx) { return data[idx]; }
  constexpr const T &operator[](std::size_t idx) const { return data[idx]; }

  // Iterator to start of row 'r' in the active area
  constexpr auto row_begin(size_t r) {
    return data.begin() + (r + padding) * stride + padding;
  }

  // Pointer to start of row 'r' in the active area
  constexpr auto row_ptr(size_t r) const {
    return data.data() + (r + padding) * stride + padding;
  }

  // Coordinate conversions
  constexpr std::size_t index_of(std::size_t r, std::size_t c) const {
    return (r + padding) * stride + (c + padding);
  }

  // Should only use on valid active area indices
  constexpr std::pair<std::size_t, std::size_t>
  coord_of(std::size_t idx) const {
    std::size_t r = (idx / stride) - padding;
    std::size_t c = (idx % stride) - padding;
    return {r, c};
  }

  // Count neighbors with specific value
  constexpr int count_neighbours(std::size_t idx, T val,
                                 bool diagonal = true) const {
    int cnt = 0;
    std::span<const int> offs = diagonal ? std::span<const int>(offsets_8)
                                         : std::span<const int>(offsets_4);
    for (int off : offs) {
      if (data[idx + off] == val)
        cnt++;
    }
    return cnt;
  }

  constexpr T peek(std::size_t idx, int dy, int dx) const {
    return data[idx + (dy * (int)stride) + dx];
  }

  constexpr bool in_bounds(int r, int c) const noexcept {
    return r >= 0 && static_cast<std::size_t>(r) < rows && c >= 0 &&
           static_cast<std::size_t>(c) < cols;
  }

  constexpr std::size_t find(T val) const {
    auto it = std::ranges::find(data, val);
    if (it == data.end())
      return std::string::npos;
    return std::distance(data.begin(), it);
  }

  constexpr std::vector<std::size_t> find_all(T val) const {
    std::vector<std::size_t> hits;
    for (std::size_t r = 0; r < rows; ++r) {
      for (std::size_t c = 0; c < cols; ++c) {
        std::size_t idx = index_of(r, c);
        if (data[idx] == val)
          hits.push_back(idx);
      }
    }
    return hits;
  }

  constexpr void print() const {
    if !consteval {
      for (std::size_t j = 0; j < rows; j++) {
        for (std::size_t i = 0; i < cols; i++) {
          if constexpr (std::is_same_v<T, char>)
            std::print("{}", operator()(j, i));
          else
            std::print("{} ", operator()(j, i));
        }
        std::println("");
      }
    }
  }
};

} // namespace Grid

#endif // GRID_H
