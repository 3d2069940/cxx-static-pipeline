
#ifndef CXXSPL_STAGE_HPP
#define CXXSPL_STAGE_HPP

#include <type_traits>
#include <utility>

#include <cxxspl/detail/fixed_string.hpp>

namespace cxxspl
{

namespace detail
{

template<fixed_string Name, class Fn, bool Keep = false>
class stage_impl
{
public:
  static constexpr bool keep = Keep;

  // The constraint keeps this from hijacking copies of non-const lvalue stages
  template<class F>
    requires (!std::is_same_v<std::remove_cvref_t<F>, stage_impl>)
  constexpr explicit stage_impl(F && fn) noexcept(std::is_nothrow_constructible_v<Fn, F>) :
    m_fn(std::forward<F>(fn))
  {}

  constexpr auto name() const noexcept { return name_value; }

  static constexpr auto name_value = Name;

  Fn m_fn;
};

} // namespace detail

struct keep_t {};

// stage<"name">(fn) | keep — the result stays readable via kept<"name">(ctx) in later stages
inline constexpr keep_t keep{};

template<detail::fixed_string Name, class Fn>
constexpr auto operator |(detail::stage_impl<Name, Fn> s, keep_t)
  noexcept(std::is_nothrow_move_constructible_v<Fn>)
{
  static_assert(!Name.view().empty(), "cxxspl: keep requires a named stage");
  return detail::stage_impl<Name, Fn, true>{std::move(s.m_fn)};
}

template<detail::fixed_string Name = "", class Stage>
constexpr auto stage(Stage && s)
  noexcept(std::is_nothrow_constructible_v<std::remove_cvref_t<Stage>, Stage>)
{
  return detail::stage_impl<Name, std::remove_cvref_t<Stage>>{std::forward<Stage>(s)};
}

} // namespace cxxspl

#endif // CXXSPL_STAGE_HPP
