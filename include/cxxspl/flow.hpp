#ifndef CXXSPL_FLOW_HPP
#define CXXSPL_FLOW_HPP

#include <functional>
#include <optional>
#include <type_traits>
#include <utility>

#include <cxxspl/stage.hpp>
#include <cxxspl/detail/fixed_string.hpp>

namespace cxxspl
{

namespace detail
{

// Predicates take the input by const reference and may take the context as the last argument
template<class P, class Ctx, class... In>
concept predicate_for =
  std::is_invocable_v<P &, const In &..., Ctx &> || std::is_invocable_v<P &, const In &...>;

template<class P, class Ctx, class... In>
constexpr decltype(auto) call_predicate(P & pred, Ctx & ctx, const In &... in)
{
  if constexpr (std::is_invocable_v<P &, const In &..., Ctx &>)
  {
    return std::invoke(pred, in..., ctx);
  }
  else
  {
    return std::invoke(pred, in...);
  }
}

template<class T>
inline constexpr bool is_optional_v = false;

template<class T>
inline constexpr bool is_optional_v<std::optional<T>> = true;

template<class T>
struct optional_value { using type = void; };

template<class T>
struct optional_value<std::optional<T>> { using type = T; };

struct stop_tag {};
struct fail_tag {};

// Passes the input on unchanged; stop_if stops the pipe on true or a value, fail_if fails it on an error
template<class Tag, fixed_string Name, class Pred>
struct check_impl
{
  static constexpr auto name_value = Name;
  static constexpr bool keep = false;

  Pred m_fn;
};

template<class T, class Tag>
inline constexpr bool is_check_v = false;

template<class Tag, fixed_string Name, class Pred>
inline constexpr bool is_check_v<check_impl<Tag, Name, Pred>, Tag> = true;

template<class T>
inline constexpr bool is_stop_v = is_check_v<T, stop_tag>;

template<class T>
inline constexpr bool is_fail_v = is_check_v<T, fail_tag>;

template<class T>
inline constexpr bool is_flow_v = is_stop_v<T> || is_fail_v<T>;

template<class T>
inline constexpr bool is_stage_impl_v = false;

template<fixed_string Name, class Fn, bool Keep>
inline constexpr bool is_stage_impl_v<stage_impl<Name, Fn, Keep>> = true;

template<class T>
inline constexpr bool is_stage_v = is_stage_impl_v<T> || is_flow_v<T>;

template<class T>
inline constexpr bool is_branch_arm_v = !is_flow_v<T>;

template<fixed_string Name, class Fn>
inline constexpr bool is_branch_arm_v<stage_impl<Name, Fn, true>> = false;

template<class S>
constexpr auto unwrap_stage(S && s)
{
  if constexpr (is_stage_impl_v<std::remove_cvref_t<S>>)
    return std::forward<S>(s).m_fn;
  else
    return std::remove_cvref_t<S>(std::forward<S>(s));
}

template<class S>
using unwrapped_stage_t = decltype(unwrap_stage(std::declval<S>()));

template<class Pred, class Then, class Else>
struct branch_fn
{
  Pred pred;
  Then then_fn;
  Else else_fn;

  template<class Ctx, class... In>
  static constexpr bool callable =
    predicate_for<Pred, Ctx, std::remove_cvref_t<In>...> &&
    std::is_invocable_v<Then &, In &&..., Ctx &> &&
    std::is_invocable_v<Else &, In &&..., Ctx &>;

  template<class In, class Ctx>
    requires callable<Ctx, In>
  constexpr std::invoke_result_t<Then &, In &&, Ctx &> operator ()(In && in, Ctx & ctx)
  {
    return dispatch(ctx, std::forward<In>(in));
  }

  template<class Ctx>
    requires callable<Ctx>
  constexpr std::invoke_result_t<Then &, Ctx &> operator ()(Ctx & ctx)
  {
    return dispatch(ctx);
  }

private:
  template<class Ctx, class... In>
  constexpr std::invoke_result_t<Then &, In &&..., Ctx &> dispatch(Ctx & ctx, In &&... in)
  {
    static_assert(
      std::is_same_v<std::invoke_result_t<Then &, In &&..., Ctx &>,
                     std::invoke_result_t<Else &, In &&..., Ctx &>>,
      "cxxspl: branch: then and else stages must return the same type");

    if (call_predicate(pred, ctx, in...))
      return std::invoke(then_fn, std::forward<In>(in)..., ctx);
    return std::invoke(else_fn, std::forward<In>(in)..., ctx);
  }
};

} // namespace detail

// pred(in[, ctx]) -> bool selects then_stage or else_stage; both get (in, ctx) and return the same type
template<detail::fixed_string Name = "", class Pred, class Then, class Else>
constexpr auto branch(Pred && pred, Then && then_stage, Else && else_stage)
{
  static_assert(
    detail::is_branch_arm_v<std::remove_cvref_t<Then>> &&
    detail::is_branch_arm_v<std::remove_cvref_t<Else>>,
    "cxxspl: branch: then and else must be callables or stages without keep (not stop_if/fail_if)");

  using Fn = detail::branch_fn<
    std::remove_cvref_t<Pred>,
    detail::unwrapped_stage_t<Then>,
    detail::unwrapped_stage_t<Else>>;

  return stage<Name>(Fn{
    std::forward<Pred>(pred),
    detail::unwrap_stage(std::forward<Then>(then_stage)),
    detail::unwrap_stage(std::forward<Else>(else_stage))});
}

// pred(in[, ctx]) -> std::optional<R>: a value finishes the pipe with R; bool for pipes without output
template<detail::fixed_string Name = "", class Pred>
constexpr auto stop_if(Pred && pred)
{
  return detail::check_impl<detail::stop_tag, Name, std::remove_cvref_t<Pred>>{std::forward<Pred>(pred)};
}

// pred(in[, ctx]) -> std::optional<E>: a value fails the pipe with E
template<detail::fixed_string Name = "", class Pred>
constexpr auto fail_if(Pred && pred)
{
  return detail::check_impl<detail::fail_tag, Name, std::remove_cvref_t<Pred>>{std::forward<Pred>(pred)};
}

} // namespace cxxspl

#endif // CXXSPL_FLOW_HPP
