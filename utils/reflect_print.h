#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <format>
#include <meta>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

template <typename T>
concept StringLike = std::convertible_to<T, std::string_view>;

template <typename T>
concept ReflectableStruct =
    std::is_class_v<T> && !std::ranges::range<T> && !StringLike<T> &&
    !requires(T a) { typename T::value_type; };

template <typename T>
concept FormattableRange = std::ranges::input_range<T> && !StringLike<T>;

template <typename T>
concept MapLikeRange = FormattableRange<T> && requires {
  typename std::remove_cvref_t<T>::mapped_type;
};

namespace reflect_detail {

template <typename E> consteval std::size_t enumerator_count() {
  return std::meta::enumerators_of(^^E).size();
}

template <typename E> consteval auto get_enumerators() {
  constexpr std::size_t N = enumerator_count<E>();
  if constexpr (N == 0) {
    return 0;
  } else {
    std::array<std::meta::info, N> arr{};
    auto vec = std::meta::enumerators_of(^^E);
    for (std::size_t i = 0; i < N; ++i) {
      arr[i] = vec[i];
    }
    return arr;
  }
}

template <typename T> consteval std::size_t member_count() {
  return std::meta::nonstatic_data_members_of(
             ^^T, std::meta::access_context::unchecked())
      .size();
}

template <typename T> consteval auto get_members() {
  constexpr std::size_t N = member_count<T>();
  if constexpr (N == 0) {
    return 0;
  } else {
    std::array<std::meta::info, N> arr{};
    auto vec = std::meta::nonstatic_data_members_of(
        ^^T, std::meta::access_context::unchecked());
    for (std::size_t i = 0; i < N; ++i) {
      arr[i] = vec[i];
    }
    return arr;
  }
}

template <typename Val, typename Out>
auto format_child(Out out, const Val &val, bool pretty, int indent) {
  using Raw = std::remove_cvref_t<Val>;
  if constexpr (StringLike<Raw>) {
    return std::format_to(out, "\"{}\"", val);
  } else if constexpr (ReflectableStruct<Raw> || FormattableRange<Raw>) {
    if (pretty) {
      return std::vformat_to(out, std::format("{{:{}p}}", indent),
                             std::make_format_args(val));
    }
  }
  return std::format_to(out, "{}", val);
}

struct pretty_spec {
  bool pretty = false;
  int indent = 0;

  constexpr auto parse(std::format_parse_context &ctx) {
    auto it = ctx.begin();
    while (it != ctx.end() && *it >= '0' && *it <= '9') {
      indent = indent * 10 + (*it - '0');
      ++it;
    }
    if (it != ctx.end() && *it == 'p') {
      pretty = true;
      ++it;
    }
    return it;
  }
};

} // namespace reflect_detail

template <typename E>
  requires std::is_enum_v<E>
struct std::formatter<E, char> : std::formatter<std::string_view, char> {
  auto format(E val, std::format_context &ctx) const {
    std::string_view name = "<unknown>";
    if constexpr (reflect_detail::enumerator_count<E>() > 0) {
      static constexpr auto enums = reflect_detail::get_enumerators<E>();
      template for (constexpr auto e : enums) {
        if (val == [:e:]) {
          name = std::meta::identifier_of(e);
          break;
        }
      }
    }
    return std::formatter<std::string_view, char>::format(name, ctx);
  }
};

template <typename T1, typename T2>
struct std::formatter<std::pair<T1, T2>> : reflect_detail::pretty_spec {
  auto format(const std::pair<T1, T2> &p, std::format_context &ctx) const {
    auto out = ctx.out();
    out = reflect_detail::format_child(out, p.first, pretty, indent);
    out = std::format_to(out, ": ");
    return reflect_detail::format_child(out, p.second, pretty, indent);
  }
};

template <FormattableRange R>
struct std::formatter<R> : reflect_detail::pretty_spec {
  auto format(const R &range, std::format_context &ctx) const {
    auto out = ctx.out();
    constexpr bool is_map = MapLikeRange<R>;
    const char open = is_map ? '{' : '[';
    const char close = is_map ? '}' : ']';

    if (std::ranges::empty(range)) {
      return std::format_to(out, "{}{}", open, close);
    }

    out = std::format_to(out, "{}", open);
    bool first = true;
    for (const auto &elem : range) {
      if (!first) {
        out = std::format_to(out, ",");
      }
      if (pretty) {
        out = std::format_to(out, "\n{:>{}}", "", indent + 2);
      } else if (!first) {
        out = std::format_to(out, " ");
      }
      first = false;
      out = reflect_detail::format_child(out, elem, pretty, indent + 2);
    }
    if (pretty) {
      out = std::format_to(out, "\n{:>{}}{}", "", indent, close);
    } else {
      out = std::format_to(out, "{}", close);
    }
    return out;
  }
};

template <ReflectableStruct T>
struct std::formatter<T> : reflect_detail::pretty_spec {
  auto format(const T &obj, std::format_context &ctx) const {
    auto out = ctx.out();
    constexpr auto type_info = ^^T;
    constexpr std::size_t N = reflect_detail::member_count<T>();

    out = std::format_to(out, "{}{{", std::meta::identifier_of(type_info));

    if constexpr (N > 0) {
      static constexpr auto members = reflect_detail::get_members<T>();
      const bool multiline = pretty && !std::is_trivially_copyable_v<T>;
      bool first = true;

      template for (constexpr auto member : members) {
        if (!first) {
          out = std::format_to(out, ",");
        }
        if (multiline) {
          out = std::format_to(out, "\n{:>{}}.{} = ", "", indent + 2,
                               std::meta::identifier_of(member));
        } else {
          out = std::format_to(out, "{}.{} = ", first ? "" : " ",
                               std::meta::identifier_of(member));
        }
        first = false;
        out = reflect_detail::format_child(out, obj.[:member:], pretty,
                                                              indent + 2);
      }
      if (multiline) {
        out = std::format_to(out, "\n{:>{}}", "", indent);
      }
    }

    return std::format_to(out, "}}");
  }
};
