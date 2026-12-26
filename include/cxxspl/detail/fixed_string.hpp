#ifndef CXXSPL_DETAIL_FIXED_STRING_HPP
#define CXXSPL_DETAIL_FIXED_STRING_HPP

#include <algorithm>
#include <compare>
#include <cstddef>
#include <string_view>

namespace cxxspl::detail
{

template <std::size_t N>
struct fixed_string
{
  static_assert(
    N > 0,
    "cxxspl: fixed_string requires a null-terminated string"
  );

  constexpr fixed_string() noexcept = default;

  constexpr fixed_string(const char (&str)[N]) noexcept
  {
    std::copy_n(str, N, data);
  }

  constexpr const char * c_str() const noexcept
  {
    return data;
  }
  constexpr std::size_t size() const noexcept
  {
    return N - 1;
  }
  constexpr std::string_view view() const noexcept
  {
    return {data, N - 1};
  }

  constexpr auto operator<=>(const fixed_string &) const noexcept = default;

  char data[N]{};
};

template <std::size_t N>
fixed_string(const char (&)[N]) -> fixed_string<N>;

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_FIXED_STRING_HPP
