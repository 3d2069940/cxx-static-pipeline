#ifndef CXXSPL_DETAIL_COMMON_HPP
#define CXXSPL_DETAIL_COMMON_HPP

#include <functional>
#include <type_traits>
#include <utility>

namespace cxxspl::detail
{

// Stands for void where an object is needed
struct nothing
{
};

template <class T>
using wrap_void = std::conditional_t<std::is_void_v<T>, nothing, T>;

template <class T>
using unwrap_void = std::conditional_t<std::is_same_v<T, nothing>, void, T>;

// Which arguments a stage takes
template <class Fn, class Ctx, class... In>
struct callable
{
  static constexpr bool with_ctx    = std::is_invocable_v<Fn &, In..., Ctx &>;
  static constexpr bool without_ctx = std::is_invocable_v<Fn &, In...>;

  static constexpr bool any       = with_ctx || without_ctx;
  static constexpr bool ambiguous = with_ctx && without_ctx;
};

// f(in, ctx) or f(in); without input f(ctx) or f()
template <class Fn, class Ctx, class... In>
constexpr decltype(auto) call(Fn & fn, Ctx & ctx, In &&... in)
{
  if constexpr (callable<Fn, Ctx, In...>::with_ctx)
  {
    return std::invoke(fn, std::forward<In>(in)..., ctx);
  }
  else
  {
    return std::invoke(fn, std::forward<In>(in)...);
  }
}

template <class Fn, class Ctx, class... In>
using call_t = decltype(call(
  std::declval<Fn &>(),
  std::declval<Ctx &>(),
  std::declval<In>()...
));

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_COMMON_HPP
