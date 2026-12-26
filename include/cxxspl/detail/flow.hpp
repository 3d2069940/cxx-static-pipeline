#ifndef CXXSPL_DETAIL_FLOW_HPP
#define CXXSPL_DETAIL_FLOW_HPP

#include <cstddef>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include <cxxspl/context.hpp>
#include <cxxspl/detail/common.hpp>
#include <cxxspl/detail/problem.hpp>
#include <cxxspl/detail/result.hpp>
#include <cxxspl/detail/state.hpp>
#include <cxxspl/detail/type_list.hpp>
#include <cxxspl/stage.hpp>

// A flow says what to do with one stage. It is only a type: flow_of picks it
// for the stage, make_flows builds the list for the whole pipe, exec runs it
// and returns false if the pipe has failed

namespace cxxspl::detail
{

// What a flow works with at run time
template <class Stages, class Frame, class Session>
struct run_env
{
  const Stages &   stages;
  Frame &          frame;
  Session &        session;
  std::string_view pipe;
};

// What the handler does with an error of type E. Ctx is the context of the
// stage that has failed, T is the value it was to return
template <class Stage, class Ctx, class T, class E>
struct handling
{
  using fn = const decltype(Stage::m_fn);

  static constexpr bool accepts   = callable<fn, Ctx, E>::any;
  static constexpr bool ambiguous = callable<fn, Ctx, E>::ambiguous;

  static constexpr bool needs_const =
    !accepts && callable<std::remove_const_t<fn>, Ctx, E>::any;

  static consteval auto call_result()
  {
    if constexpr (accepts)
    {
      return std::type_identity<call_t<fn, Ctx, E>>{};
    }
    else
    {
      return std::type_identity<nothing>{};
    }
  }

  using returned = typename decltype(call_result())::type;

  static constexpr bool wrong_type =
    accepts && (Stage::kind == stage_kind::on_error
                  ? !std::is_convertible_v<returned, unwrap_void<T>>
                  : std::is_void_v<returned>);

  // Errors that are there after the handler instead of E
  static consteval auto errors_after()
  {
    if constexpr (!accepts)
    {
      return type_list<E>{};
    }
    else if constexpr (Stage::kind == stage_kind::on_error)
    {
      return type_list<>{};
    }
    else
    {
      return typename error_list<std::remove_cvref_t<returned>>::type{};
    }
  }
};

// Stage number I, or nothing if it is not a handler
template <std::size_t I, class... Stages>
constexpr auto handler_at(const std::tuple<Stages...> &)
{
  if constexpr (I < sizeof...(Stages))
  {
    using Stage = std::tuple_element_t<I, std::tuple<Stages...>>;

    if constexpr (Stage::kind != stage_kind::call)
    {
      return std::type_identity<Stage>{};
    }
    else
    {
      return std::type_identity<nothing>{};
    }
  }
  else
  {
    return std::type_identity<nothing>{};
  }
}

// The stage with this ctx has failed, I is the number of the next handler. True
// if the error became the value Output
template <std::size_t I, class Output, class Ctx, class E>
constexpr bool handle(auto & env, Ctx & ctx, E & error)
{
  using T     = typename Output::stored;
  using Stage = typename decltype(handler_at<I>(env.stages))::type;

  if constexpr (std::is_same_v<Stage, nothing>)
  {
    // The error leaves the pipe
    const auto & seen = error;
    if constexpr (requires { env.session.on_failure(ctx.where(), seen); })
    {
      env.session.on_failure(ctx.where(), seen);
    }
    env.frame.fail(std::move(error));
    return false;
  }
  else if constexpr (!handling<Stage, Ctx, T, E>::accepts)
  {
    return handle<I + 1, Output>(env, ctx, error);
  }
  else
  {
    auto & fn = std::get<I>(env.stages).m_fn;

    if constexpr (Stage::kind == stage_kind::map_error)
    {
      auto mapped = call(fn, ctx, std::move(error));
      return visit_error(
        mapped,
        [&](auto & e) { return handle<I + 1, Output>(env, ctx, e); }
      );
    }
    else if constexpr (std::is_same_v<T, nothing>)
    {
      call(fn, ctx, std::move(error));
      env.frame.template put<Output::place>();
      return true;
    }
    else
    {
      T value = call(fn, ctx, std::move(error));
      env.frame.template put<Output::place>(std::move(value));
      return true;
    }
  }
}

// Has nothing to do in its turn: call_flow calls the handler if its stage fails
template <class State, class... Handling>
struct handler_flow
{
  using values = type_list<>;
  using next   = typename State::template with_errors<
    merge_unique_t<decltype(Handling::errors_after())...>>;

  static constexpr bool exec(auto &)
  {
    return true;
  }
};

template <std::size_t I, class Stage, class State>
consteval auto handler_flow_of()
{
  using Fn  = const decltype(Stage::m_fn);
  using Ctx = typename State::failed_context;
  using T   = typename State::value::stored;

  auto pick = []<class... Handling>(type_list<Handling...>)
  {
    if constexpr ((Handling::ambiguous || ...))
    {
      return ambiguous_at<I, Stage::name, Fn>{};
    }
    else if constexpr ((Handling::needs_const || ...))
    {
      return not_const_at<I, Stage::name, Fn>{};
    }
    else if constexpr (!(Handling::accepts || ...))
    {
      return unused_handler_at<I, Stage::name, typename State::errors, Fn>{};
    }
    else if constexpr ((Handling::wrong_type || ...))
    {
      using Returned = type_list<typename Handling::returned...>;
      return bad_handler_at<I, Stage::name, Returned, unwrap_void<T>>{};
    }
    else
    {
      return handler_flow<State, Handling...>{};
    }
  };

  return [&]<class... E>(type_list<E...>)
  {
    return pick(type_list<handling<Stage, Ctx, T, E>...>{});
  }(typename State::errors{});
}

template <std::size_t I, class Stage, class State, class R>
struct call_flow
{
  using input   = typename State::value;
  using context = typename State::context;
  using result  = outcome<R>;
  using output =
    stage_value<input::place + 1, typename result::value, Stage::key>;

  using values = type_list<output>;

  using next = state<
    output,
    std::conditional_t<
      Stage::keep,
      typename context::template with<typename output::kept_slot>,
      context>,
    context,
    typename result::errors,
    typename State::left>;

  static constexpr bool exec(auto & env)
  {
    auto &  frame = env.frame;
    context ctx{frame, env.session, location{env.pipe, Stage::name.view(), I}};

    auto run = [&]<class... In>(type_list<In...>) -> decltype(auto)
    {
      return call(
        std::get<I>(env.stages).m_fn,
        ctx,
        static_cast<In>(input::read(frame.template get<input::place>()))...
      );
    };

    bool ok = true;

    if constexpr (std::is_void_v<R>)
    {
      run(typename input::args{});
      frame.template put<output::place>();
    }
    else if constexpr (!result::fallible)
    {
      frame.template put<output::place>(run(typename input::args{}));
    }
    else if (R r = run(typename input::args{}); !r)
    {
      ok = visit_error(
        r.error(),
        [&](auto & e) { return handle<I + 1, output>(env, ctx, e); }
      );
    }
    else if constexpr (std::is_same_v<typename result::value, nothing>)
    {
      frame.template put<output::place>();
    }
    else
    {
      frame.template put<output::place>(*std::move(r));
    }

    frame.template drop<input::place>();
    return ok;
  }
};

template <std::size_t I, class Stage, class State>
consteval auto call_flow_of()
{
  using Ctx = typename State::context;
  using Fn  = const decltype(Stage::m_fn);

  return []<class... In>(type_list<In...>)
  {
    if constexpr (callable<Fn, Ctx, In...>::ambiguous)
    {
      return ambiguous_at<I, Stage::name, Fn>{};
    }
    else if constexpr (callable<Fn, Ctx, In...>::any)
    {
      using R = std::remove_cvref_t<call_t<Fn, Ctx, In...>>;

      // A broken nested pipe returns the type that says what is wrong
      if constexpr (!valid<R>)
      {
        return R{};
      }
      else if constexpr (
        Stage::keep && std::is_same_v<typename outcome<R>::value, nothing>
      )
      {
        return void_keep_at<I, Stage::name>{};
      }
      else
      {
        return call_flow<I, Stage, State, R>{};
      }
    }
    else if constexpr (callable<std::remove_const_t<Fn>, Ctx, In...>::any)
    {
      return not_const_at<I, Stage::name, Fn>{};
    }
    else
    {
      return broken_at<I, Stage::name, type_list<In...>, Fn>{};
    }
  }(typename State::value::args{});
}

template <std::size_t I, class Stage, class State>
consteval auto flow_of()
{
  if constexpr (Stage::kind == stage_kind::call)
  {
    return call_flow_of<I, Stage, State>();
  }
  else
  {
    return handler_flow_of<I, Stage, State>();
  }
}

// type_list of flows, or what is wrong with the first bad stage
template <std::size_t I, class State, class Stage, class... Rest, class... Done>
consteval auto make_flows(type_list<Done...>)
{
  using Flow = decltype(flow_of<I, Stage, State>());

  if constexpr (!valid<Flow>)
  {
    return Flow{};
  }
  else if constexpr (sizeof...(Rest) == 0)
  {
    return type_list<Done..., Flow>{};
  }
  else
  {
    return make_flows<I + 1, typename Flow::next, Rest...>(
      type_list<Done..., Flow>{}
    );
  }
}

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_FLOW_HPP
