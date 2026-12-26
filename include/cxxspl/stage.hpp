#ifndef CXXSPL_STAGE_HPP
#define CXXSPL_STAGE_HPP

#include <type_traits>
#include <utility>

#include <cxxspl/detail/common.hpp>
#include <cxxspl/detail/fixed_string.hpp>

namespace cxxspl
{

namespace detail
{

enum class stage_kind
{
  call,
  on_error,
  map_error
};

// Name is for locations and messages. Key is the name of the kept result, empty
// if it is not kept
template <stage_kind Kind, fixed_string Name, class Fn, fixed_string Key = "">
struct stage_impl
{
  using stage_tag = void;

  static constexpr auto kind = Kind;
  static constexpr auto name = Name;
  static constexpr auto key  = Key;
  static constexpr bool keep = !Key.view().empty();

  Fn m_fn;
};

template <class S>
constexpr auto as_stage(S && s)
{
  using T = std::decay_t<S>;

  if constexpr (requires { typename T::stage_tag; })
  {
    return T(std::forward<S>(s));
  }
  // A nested pipe is a stage with the name of the pipe
  else if constexpr (requires { typename T::pipe_tag; })
  {
    return stage_impl<stage_kind::call, T::name, T>{std::forward<S>(s)};
  }
  else
  {
    return stage_impl<stage_kind::call, "", T>{std::forward<S>(s)};
  }
}

template <fixed_string Key>
struct keep_as_t
{
  static_assert(!Key.view().empty(), "cxxspl: keep_as requires a name");
};

template <class S, fixed_string Key>
constexpr auto operator|(S && s, keep_as_t<Key>)
{
  auto stage  = as_stage(std::forward<S>(s));
  using Stage = decltype(stage);

  static_assert(
    Stage::kind == stage_kind::call,
    "cxxspl: keep_as goes after the stage that returns the value, not after an "
    "error handler"
  );
  static_assert(!Stage::keep, "cxxspl: the value already has a keep_as name");

  return stage_impl<Stage::kind, Stage::name, decltype(stage.m_fn), Key>{
    std::move(stage.m_fn)
  };
}

} // namespace detail

// fn(in[, ctx]), or fn([ctx]) without input
template <detail::fixed_string Name = "", class Fn>
constexpr auto stage(Fn && fn)
{
  using detail::stage_kind;

  return detail::stage_impl<stage_kind::call, Name, std::decay_t<Fn>>{
    std::forward<Fn>(fn)
  };
}

// stage | keep_as<"name">: later stages can read the result with
// kept<"name">(ctx)
template <detail::fixed_string Key>
inline constexpr detail::keep_as_t<Key> keep_as{};

// Handlers go right after the stage that can fail, there may be several in a
// row. An error that none of them accepts ends the pipe.
//
// fn(error[, ctx]) returns the value to go on with, the rest of the handlers
// are skipped
template <class Fn>
constexpr auto on_error(Fn && fn)
{
  using detail::stage_kind;

  return detail::stage_impl<stage_kind::on_error, "on_error", std::decay_t<Fn>>{
    std::forward<Fn>(fn)
  };
}

// fn(error[, ctx]) returns another error, the next handler gets it
template <class Fn>
constexpr auto map_error(Fn && fn)
{
  using detail::stage_kind;

  return detail::
    stage_impl<stage_kind::map_error, "map_error", std::decay_t<Fn>>{
      std::forward<Fn>(fn)
    };
}

} // namespace cxxspl

#endif // CXXSPL_STAGE_HPP
