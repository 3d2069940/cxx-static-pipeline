#ifndef CXXSPL_PIPE_HPP
#define CXXSPL_PIPE_HPP

#include <cstddef>
#include <expected>
#include <memory>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include <cxxspl/context.hpp>
#include <cxxspl/detail/common.hpp>
#include <cxxspl/detail/fixed_string.hpp>
#include <cxxspl/detail/flow.hpp>
#include <cxxspl/detail/frame.hpp>
#include <cxxspl/detail/result.hpp>
#include <cxxspl/detail/type_list.hpp>
#include <cxxspl/stage.hpp>

#define CXXSPL_NODISCARD [[nodiscard]]
#define CXXSPL_UNUSED [[maybe_unused]]

#if defined(__GNUC__) || defined(__clang__)
#define CXXSPL_NOINLINE __attribute__((noinline)) inline
#elif defined(_MSC_VER)
#define CXXSPL_NOINLINE __declspec(noinline) inline
#else
#define CXXSPL_NOINLINE inline
#endif

namespace cxxspl
{

struct no_session
{
};

namespace detail
{

// kept<"name"> would not know which value to return
template <class... Stages>
consteval bool unique_keys()
{
  constexpr std::size_t N = sizeof...(Stages);

  const std::string_view keys[]{Stages::key.view()...};

  for (std::size_t i = 0; i < N; ++i)
  {
    for (std::size_t j = i + 1; j < N; ++j)
    {
      if (!keys[i].empty() && keys[i] == keys[j])
      {
        return false;
      }
    }
  }
  return true;
}

template <fixed_string Name, class Session, class... Stages>
class pipe_impl
{
  static constexpr bool has_session = !std::is_same_v<Session, no_session>;

  template <class Ctx>
  static constexpr bool accepts_session =
    !has_session ||
    std::is_convertible_v<decltype(std::declval<Ctx &>().session()), Session &>;

public:

  using pipe_tag = void;

  static constexpr auto name = Name;

  constexpr explicit pipe_impl(std::in_place_t, Stages &&... stages)
    : m_stages(std::move(stages)...)
  {
  }

  template <class In>
    requires(!has_session)
  CXXSPL_NODISCARD constexpr auto run(In && in) const
  {
    no_session session;
    return start(std::forward<In>(in), session);
  }

  CXXSPL_NODISCARD constexpr auto run() const
    requires(!has_session)
  {
    return run(nothing{});
  }

  template <class In>
    requires(has_session)
  CXXSPL_NODISCARD constexpr auto run(In && in, Session & session) const
  {
    return start(std::forward<In>(in), session);
  }

  CXXSPL_NODISCARD constexpr auto run(Session & session) const
    requires(has_session)
  {
    return start(nothing{}, session);
  }

  // As a stage of another pipe
  template <class In, is_context Ctx>
    requires(accepts_session<Ctx>)
  CXXSPL_NODISCARD constexpr auto operator()(In && in, Ctx & ctx) const
  {
    if constexpr (has_session)
    {
      return run(std::forward<In>(in), ctx.session());
    }
    else
    {
      return run(std::forward<In>(in));
    }
  }

  template <is_context Ctx>
    requires(accepts_session<Ctx>)
  CXXSPL_NODISCARD constexpr auto operator()(Ctx & ctx) const
  {
    return operator()(nothing{}, ctx);
  }

private:

  template <class In>
  constexpr auto start(In && in, Session & session) const
  {
    static_assert(
      unique_keys<Stages...>(),
      "cxxspl: keep_as names must be unique inside a pipe"
    );

    using Keys = merge_unique_t<std::conditional_t<
      Stages::keep,
      type_list<key<Stages::key>>,
      type_list<>>...>;

    using Start = state<pipe_input<In>, stage_context<Session, Keys>>;
    using Flows = decltype(make_flows<0, Start, Stages...>(type_list<>{}));

    static_assert(
      free_of<Flows, problem::not_callable>,
      "cxxspl: stage cannot be called with the result of the previous one"
    );
    static_assert(
      free_of<Flows, problem::not_const>,
      "cxxspl: stage must be callable as const: make operator() const, do not "
      "use mutable lambdas"
    );
    static_assert(
      free_of<Flows, problem::ambiguous>,
      "cxxspl: stage can be called both with and without ctx"
    );
    static_assert(
      free_of<Flows, problem::void_keep>,
      "cxxspl: keep_as is applied to a stage that returns no value"
    );
    static_assert(
      free_of<Flows, problem::unused_handler>,
      "cxxspl: error handler accepts none of the errors of the stage before it"
    );
    static_assert(
      free_of<Flows, problem::bad_handler>,
      "cxxspl: on_error must return the value of the stage before it, "
      "map_error must return an error"
    );

    if constexpr (valid<Flows>)
    {
      return walk<Start>(Flows{}, std::addressof(in), session);
    }
    else
    {
      return Flows{};
    }
  }

  template <class Start, class... Flows>
  constexpr auto walk(type_list<Flows...>, auto * in, Session & session) const
  {
    using Last =
      std::tuple_element_t<sizeof...(Flows) - 1, std::tuple<Flows...>>;
    using End   = typename Last::next;
    using Value = typename End::value;
    using T     = unwrap_void<typename Value::stored>;
    using Error = typename run_error<typename End::left>::type;
    using Frame = frame<
      Error,
      merge_unique_t<
        type_list<typename Start::value>,
        typename Flows::values...>>;

    constexpr bool fallible = !std::is_same_v<Error, nothing>;
    using Return = std::conditional_t<fallible, std::expected<T, Error>, T>;

    Frame frame;
    frame.template put<0>(in);

    run_env env{m_stages, frame, session, Name.view()};

    CXXSPL_UNUSED const bool ok = (step<Flows>(env) && ...);
    if constexpr (fallible)
    {
      if (!ok)
      {
        return Return(std::unexpect, std::move(frame.error()));
      }
    }

    if constexpr (std::is_void_v<T>)
    {
      return Return();
    }
    else
    {
      return Return(std::move(frame.template get<Value::place>()));
    }
  }

  // Not inlined, or temporaries of all the stages would share one stack frame
  template <class Flow>
  CXXSPL_NOINLINE static constexpr bool step(auto & env)
  {
    return Flow::exec(env);
  }

  std::tuple<Stages...> m_stages;
};

} // namespace detail

// Without a session: run(in) or run(). With it: run(in, session) or
// run(session)
template <
  detail::fixed_string Name = "",
  class Session             = no_session,
  class... Stages>
  requires(sizeof...(Stages) > 0)
constexpr auto pipe(Stages &&... stages)
{
  return detail::pipe_impl<
    Name,
    Session,
    decltype(detail::as_stage(std::forward<Stages>(stages)))...>{
    std::in_place,
    detail::as_stage(std::forward<Stages>(stages))...
  };
}

} // namespace cxxspl

#undef CXXSPL_NODISCARD
#undef CXXSPL_UNUSED
#undef CXXSPL_NOINLINE

#endif // CXXSPL_PIPE_HPP
