#ifndef CXXSPL_PIPE_HPP
#define CXXSPL_PIPE_HPP

#include <array>
#include <tuple>
#include <cstddef>
#include <string_view>
#include <utility>
#include <functional>
#include <type_traits>

#include <cxxspl/stage.hpp>
#include <cxxspl/flow.hpp>
#include <cxxspl/result.hpp>
#include <cxxspl/context.hpp>
#include <cxxspl/detail/fixed_string.hpp>

namespace cxxspl
{

namespace detail
{

// Instantiated only on error so the compiler prints Index, Name and Args in the note
template<std::size_t Index, fixed_string Name, class Fn, class... Args>
struct stage_not_invocable
{
  static_assert(sizeof(Fn) == 0,
    "cxxspl: stage cannot be invoked with (previous stage output, ctx); "
    "see Index, Name and Args of stage_not_invocable below");
};

struct not_invocable {};

template<class Stage>
using stage_fn_t = std::remove_cvref_t<decltype(std::declval<Stage &>().m_fn)>;

// Same diagnostic as run_from, reachable from check() without running the pipe
template<std::size_t Index, class Stage, class Ctx, class Input>
struct report_not_invocable;

template<std::size_t Index, class Stage, class Ctx, class... In>
struct report_not_invocable<Index, Stage, Ctx, type_list<In...>>
{
  using Fn = stage_fn_t<Stage>;
  using Report = std::conditional_t<is_flow_v<Stage>,
    stage_not_invocable<Index, Stage::name_value, Fn, const In &..., Ctx &>,
    stage_not_invocable<Index, Stage::name_value, Fn, In &&..., Ctx &>>;

  static constexpr bool value = sizeof(Report) != 0;
};

template<class Stage, class Fn, class Ctx, class... In>
consteval auto stage_result()
{
  if constexpr (is_flow_v<Stage>)
  {
    if constexpr (predicate_for<Fn, Ctx, std::remove_cvref_t<In>...>)
      return std::type_identity<std::remove_cvref_t<decltype(call_predicate(
        std::declval<Fn>(), std::declval<Ctx &>(), std::declval<const std::remove_cvref_t<In> &>()...))>>{};
    else
      return std::type_identity<not_invocable>{};
  }
  else if constexpr (std::is_invocable_v<Fn, In &&..., Ctx &>)
    return std::type_identity<std::remove_cvref_t<std::invoke_result_t<Fn, In &&..., Ctx &>>>{};
  else
    return std::type_identity<not_invocable>{};
}

template<class Ctx, class Result, class Value, class Errors, class Stops, class NextSlots, class NextInput>
struct step_desc
{
  using ctx = Ctx;
  using result = Result;
  using value = Value;
  using errors = Errors;
  using stops = Stops;
  using next_slots = NextSlots;
  using next_input = NextInput;

  static constexpr bool invocable = !std::is_same_v<Result, not_invocable>;
};

// What a stage does when it gets In and sees Slots; shared by the type-level walk and run_from
template<class Stage, class Session, class... Slots, class... In>
consteval auto describe_step(type_list<Slots...>, type_list<In...>)
{
  using Ctx = context<Session, Slots...>;
  using Fn = stage_fn_t<Stage> &;
  using R = typename decltype(stage_result<Stage, Fn, Ctx, In...>())::type;
  using Same = type_list<Slots...>;
  using None = type_list<>;

  if constexpr (std::is_same_v<R, not_invocable>)
    return step_desc<Ctx, R, void, None, None, Same, None>{};
  else if constexpr (is_flow_v<Stage>)
  {
    static_assert(!is_stop_v<Stage> || std::is_same_v<R, bool> || is_optional_v<R>,
      "cxxspl: stop_if predicate must return bool or std::optional<R>");
    static_assert(!is_fail_v<Stage> || is_optional_v<R>,
      "cxxspl: fail_if predicate must return std::optional<E>");

    using V = type_list<typename optional_value<R>::type>;
    return step_desc<Ctx, R, first_or_void_t<std::remove_cvref_t<In>...>,
      std::conditional_t<is_fail_v<Stage>, V, None>,
      std::conditional_t<is_stop_v<Stage>, V, None>,
      Same, type_list<In...>>{};
  }
  else
  {
    using O = outcome<R>;
    using V = typename O::value;
    using E = std::conditional_t<O::fallible, type_list<typename O::error>, None>;

    static_assert(!(Stage::keep && std::is_void_v<V>),
      "cxxspl: keep is applied to a stage that returns no value");

    if constexpr (std::is_void_v<V>)
      return step_desc<Ctx, R, V, E, None, Same, None>{};
    else if constexpr (Stage::keep)
      return step_desc<Ctx, R, V, E, None, type_list<Slots..., slot<Stage::name_value, V>>, type_list<const V &>>{};
    else
      return step_desc<Ctx, R, V, E, None, Same, type_list<V>>{};
  }
}

template<class Stage, class Session, class Slots, class Input>
using step = decltype(describe_step<Stage, Session>(Slots{}, Input{}));

template<class R, class Fn, class Ctx, class... In>
constexpr R invoke_stage(Fn & fn, Ctx & ctx, In &&... in)
{
  return std::invoke(fn, std::forward<In>(in)..., ctx);
}

// An owned input dies here, before the rest of the pipe runs, even if the stage only reads it
template<class R, class Fn, class Ctx, class In>
  requires (!std::is_lvalue_reference_v<In> && std::is_move_constructible_v<In>)
constexpr R invoke_stage(Fn & fn, Ctx & ctx, In && in)
{
  In owned(std::move(in));
  return std::invoke(fn, std::move(owned), ctx);
}

template<class Errors, class Stops, class Slots, class Input>
struct walk_state
{
  using errors = Errors;
  using stops = Stops;
  using slots = Slots;
  using input = Input;
};

template<std::size_t I, class... Stages>
using stage_at = std::tuple_element_t<I, std::tuple<Stages...>>;

template<class Output, class Errors, bool Valid = true>
struct walk_result
{
  using output = Output;
  using errors = Errors;

  static constexpr bool valid = Valid;
};

template<detail::fixed_string Name, class... Stages>
class pipe_impl
{
  static_assert(sizeof...(Stages) > 0, "cxxspl: pipe must contain at least one stage");

public:

  static constexpr auto name_value = Name;

  template<class... S>
  constexpr explicit pipe_impl(std::in_place_t, S && ...stages) :
    m_stages(std::forward<S>(stages)...)
  {}

  template<class In, class Session>
  constexpr auto run(In input, Session & session)
  {
    return run_with(session, std::move(input));
  }

  template<class Session>
  constexpr auto run(Session & session)
  {
    return run_with(session);
  }

  // Whether the pipe type-checks for this input; In... is empty for a pipe that takes none
  template<class Session, class... In>
  static consteval bool is_valid()
  {
    return walk_t<Session, type_list<std::decay_t<In>...>>::valid;
  }

  // Only the type of the argument matters, its value is never read
  template<class Session, class In>
  static consteval bool is_valid(const In &)
  {
    return is_valid<Session, In>();
  }

  // Always true: an invalid pipe fails to compile here with the stage diagnostic
  template<class Session, class... In>
  static consteval bool check()
  {
    std::ignore = sizeof(walk_t<Session, type_list<std::decay_t<In>...>, true>);
    return true;
  }

  // A pipe is a stage too: it runs in the caller's session, a failure inside becomes failure<E> outside
  template<class In, class Ctx>
  constexpr auto operator ()(In && in, Ctx & ctx)
  {
    return run(std::forward<In>(in), ctx.session());
  }

  template<class Ctx>
  constexpr auto operator ()(Ctx & ctx)
  {
    return run(ctx.session());
  }

private:

  static constexpr std::size_t last = sizeof...(Stages) - 1;

  std::tuple<Stages...> m_stages;

  template<std::size_t I, class Session, class State, bool Diagnose>
  static constexpr auto walk()
  {
    using Step = step<stage_at<I, Stages...>, Session, typename State::slots, typename State::input>;

    // run_from reports this case with a readable diagnostic
    if constexpr (!Step::invocable)
    {
      if constexpr (Diagnose)
      {
        static_assert(report_not_invocable<I, stage_at<I, Stages...>, typename Step::ctx, typename State::input>::value);
      }
      return walk_result<void, typename State::errors, false>{};
    }
    else
    {
      using E = push_all_t<typename State::errors, typename Step::errors>;
      using S = push_all_t<typename State::stops, typename Step::stops>;

      if constexpr (I == last)
        return finish_walk<typename Step::value, E>(S{});
      else
        return walk<I + 1, Session,
          walk_state<E, S, typename Step::next_slots, typename Step::next_input>, Diagnose>();
    }
  }

  template<class Output, class Errors, class... Stops>
  static constexpr auto finish_walk(type_list<Stops...>)
  {
    static_assert((stop_fits<Output, Stops> && ...),
      "cxxspl: stop_if must produce the pipe output type (or return bool when the pipe has no output)");
    return walk_result<Output, Errors>{};
  }

  template<class Session, class Input, bool Diagnose = false>
  using walk_t = decltype(walk<0, Session,
    walk_state<type_list<>, type_list<>, type_list<>, Input>, Diagnose>());

  template<class Session, class Input>
  using result_t = typename run_result<
    typename walk_t<Session, Input>::output,
    typename pipe_error<typename walk_t<Session, Input>::errors>::type
  >::type;

  template<class Session, class... In>
  constexpr auto run_with(Session & session, In &&... in)
  {
    using Result = result_t<Session, type_list<std::remove_cvref_t<In>...>>;

    return run_from<0, Result>(session, std::tuple<>{}, std::forward<In>(in)...);
  }

  template<std::size_t I, class Result, class E>
  static constexpr Result fail(E && error)
  {
    using Failure = typename Result::error_type;
    using PipeError = decltype(Failure::error);
    using StageError = std::remove_cvref_t<E>;

    constexpr auto stage = stage_at<I, Stages...>::name_value.view();

    if constexpr (std::is_same_v<PipeError, StageError>)
    {
      return std::unexpected(Failure{I, stage, std::forward<E>(error)});
    }
    else
    {
      return std::unexpected(
        Failure{
          I, stage, PipeError(std::in_place_type<StageError>, std::forward<E>(error))
        }
      );
    }
  }

  template<std::size_t I, class Result, class Session, class Slots, class... Out>
  constexpr Result next(Session & session, const Slots & slots, Out &&... out)
  {
    if constexpr (I == last)
    {
      return Result{std::forward<Out>(out)...};
    }
    else
    {
      return run_from<I + 1, Result>(session, slots, std::forward<Out>(out)...);
    }
  }

  template<std::size_t I, class Result, class Session, class... Slots, class... In>
  constexpr Result run_from(Session & session, const std::tuple<Slots...> & slots, In &&... in)
  {
    using Stage = stage_at<I, Stages...>;
    using Step  = step<Stage, Session, type_list<Slots...>, type_list<In...>>;
    using Ctx   = typename Step::ctx;
    using R     = typename Step::result;
    using Fn    = stage_fn_t<Stage>;

    Fn & fn = std::get<I>(m_stages).m_fn;

    Ctx ctx{session, Name.view(), Stage::name_value.view(), I, slots};

    if constexpr (Step::invocable == false)
    {
      static_assert(report_not_invocable<I, Stage, Ctx, type_list<In...>>::value);
      std::unreachable();
    }
    else if constexpr (is_flow_v<Stage>)
    {
      R verdict = call_predicate(fn, ctx, in...);

      if constexpr (is_fail_v<Stage>)
      {
        if (verdict)
        {
          return fail<I, Result>(std::move(*verdict));
        }
      }
      else if constexpr (std::is_same_v<R, bool>)
      {
        if (verdict)
        {
          return Result{};
        }
      }
      else if (verdict)
      {
        return Result{std::move(*verdict)};
      }
      return next<I, Result>(session, slots, std::forward<In>(in)...);
    }
    else if constexpr (std::is_void_v<R>)
    {
      invoke_stage<R>(fn, ctx, std::forward<In>(in)...);

      return next<I, Result>(session, slots);
    }
    else
    {
      using O = outcome<R>;

      // Lives in this frame until the rest of the pipe has finished, so kept slots may point into it
      R produced = invoke_stage<R>(fn, ctx, std::forward<In>(in)...);

      if constexpr (O::fallible)
      {
        if (!produced)
        {
          return fail<I, Result>(O::error_of(produced));
        }
      }
      if constexpr (std::is_void_v<typename Step::value>)
      {
        return next<I, Result>(session, slots);
      }
      else
      {
        auto & value = O::value_of(produced);

        if constexpr (Stage::keep && I != last)
        {
          return next<I, Result>(session,
            std::tuple_cat(slots, std::tuple{slot<Stage::name_value, typename Step::value>{&value}}),
            std::as_const(value));
        }
        else
        {
          return next<I, Result>(session, slots, std::move(value));
        }
      }
    }
  }
};

template<class T>
inline constexpr bool is_pipe_v = false;

template<fixed_string Name, class... Stages>
inline constexpr bool is_pipe_v<pipe_impl<Name, Stages...>> = true;

// Plain callables become unnamed stages, nested pipes become stages named after the pipe
template<class S>
constexpr auto as_stage(S && s)
{
  using T = std::remove_cvref_t<S>;

  if constexpr (is_stage_v<T>)
  {
    return T(std::forward<S>(s));
  }
  else if constexpr (is_pipe_v<T>)
  {
    return stage_impl<T::name_value, T>(std::forward<S>(s));
  }
  else
  {
    return stage_impl<"", T>(std::forward<S>(s));
  }
}

template<class S>
using as_stage_t = decltype(as_stage(std::declval<S>()));

template<class... Stages>
consteval bool unique_stage_names()
{
  const std::array<std::string_view, sizeof...(Stages)> names{Stages::name_value.view()...};
  for (std::size_t i = 0; i < names.size(); ++i)
  {
    for (std::size_t j = i + 1; j < names.size(); ++j)
    {
      if (names[i].empty() == false && names[i] == names[j])
      {
        return false;
      }
    }
  }
  return true;
}

} // namespace detail

template<detail::fixed_string Name = "", class... Stages>
constexpr auto pipe(Stages && ...stages)
{
  static_assert(detail::unique_stage_names<detail::as_stage_t<Stages>...>(),
    "cxxspl: stage names in a pipe must be unique");

  return detail::pipe_impl<Name, detail::as_stage_t<Stages>...>{
    std::in_place, detail::as_stage(std::forward<Stages>(stages))...
  };
}

} // namespace cxxspl

#endif // CXXSPL_PIPE_HPP