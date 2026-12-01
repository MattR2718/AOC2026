#ifndef INPUT_H
#define INPUT_H

#include <concepts>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <print>
#include <sstream>
#include <string>
#include <string_view>

#if defined(_WIN32)
#include <io.h>
#elif defined(__linux__) || defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace InputUtils {

// Helper to read entire stream to string
inline std::string read_stream(std::istream &in) {
  std::ostringstream sstr;
  sstr << in.rdbuf();
  return sstr.str();
}

// Require Func to be invocable with (std::string_view, Ret&)
template <typename Func, typename Ret>
concept LineParser = std::invocable<Func, std::string_view, Ret &>;

template <typename Func>
  requires std::invocable<Func, std::string_view>
constexpr void for_each_line(std::string_view content, Func &&parse_line) {
  std::size_t start = 0;
  std::size_t end = 0;

  while ((end = content.find('\n', start)) != std::string_view::npos) {
    auto line = content.substr(start, end - start);
    if (!line.empty() && line.back() == '\r') {
      line.remove_suffix(1);
    }
    parse_line(line);
    start = end + 1;
  }

  if (start < content.size()) {
    auto line = content.substr(start);
    if (!line.empty() && line.back() == '\r') {
      line.remove_suffix(1);
    }
    parse_line(line);
  }
}

// Generic input parser
// PARSE_LINE_FUNCTION should match LineParser<RETURN_TYPE>
template <typename RETURN_TYPE, LineParser<RETURN_TYPE> PARSE_LINE_FUNCTION>
RETURN_TYPE parse_input(PARSE_LINE_FUNCTION &parse_line,
                        std::string input_file_path = "") {
  RETURN_TYPE ret;
  std::string file_buffer;
  std::string_view content_view;
  bool loaded_source = false;

  // Prioritise command line file if provided
  if (!input_file_path.empty()) {
    std::println("Using file: {}", input_file_path);
    std::ifstream f(input_file_path);
    if (f.is_open()) {
      file_buffer = read_stream(f);
      content_view = file_buffer;
      loaded_source = true;
    } else {
      std::println(stderr, "Error: Failed to open file '{}'.", input_file_path);
      return ret;
    }
  }

  if (!loaded_source) {
#if defined(__cpp_pp_embed) && defined(AOC_INPUT_FILE_PATH) &&                 \
    !defined(FORCE_FILE_IO)
    // Use embedded file
    // FORCE_FILE_IO can be used to override
    static constexpr const char _input[] = {
#embed AOC_INPUT_FILE_PATH
        , '\0'};
    content_view = std::string_view(_input, sizeof(_input) - 1);

    // Prevent unused variable warning
    (void)input_file_path;
    std::println("Using embedded input");
#else
    std::println("Reading from std::cin");
    file_buffer = read_stream(std::cin);
    content_view = file_buffer;

#endif
  }

  for_each_line(content_view,
                [&](std::string_view line) { parse_line(line, ret); });

  return ret;
}

inline bool is_stdin_redirected() {
#if defined(_WIN32)
  return _isatty(_fileno(stdin)) == 0;
#elif defined(__linux__) || defined(__unix__) || defined(__APPLE__)
  return isatty(STDIN_FILENO) == 0;
#else
  return false;
#endif
}

inline std::string read_runtime_override(int argc, char **argv) {
  // Check CLI argument
  if (argc > 1 && argv[1][0] != '\0') {
    std::ifstream f(argv[1]);
    if (f.is_open()) {
      return read_stream(f);
    }
    std::println(stderr, "Error: Failed to open file '{}'.", argv[1]);
  }

  // Check redirected stdin
  if (is_stdin_redirected()) {
    return read_stream(std::cin);
  }

  return {};
}

} // namespace InputUtils

#endif // INPUT_H
