
#ifndef CXXSPL_DETAIL_FIXED_STRING_HPP
#define CXXSPL_DETAIL_FIXED_STRING_HPP

#include <cstddef>
#include <algorithm>
#include <string_view>
#include <compare>

namespace cxxspl::detail
{

template<std::size_t N>
struct fixed_string
{
  constexpr fixed_string() noexcept = default;

  constexpr fixed_string(const char (&str)[N]) noexcept
  {
    std::copy_n(str, N, data);
  }

  constexpr const char* c_str() const noexcept { return data; }
  constexpr std::size_t size()  const noexcept { return N - 1; }
  constexpr std::string_view view() const noexcept { return {data, N - 1}; }

  constexpr auto operator<=>(const fixed_string&) const noexcept = default;
  
  template<std::size_t M>
  constexpr fixed_string<N + M - 1> operator +(const fixed_string<M>& other) const noexcept
  {
    fixed_string<N + M - 1> result{};
    std::copy_n(data, N - 1, result.data);
    std::copy_n(other.data, M, result.data + N - 1);
    return result;
  }

  char data[N]{};
};

template<std::size_t N>
fixed_string(const char (&)[N]) -> fixed_string<N>;

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_FIXED_STRING_HPP
