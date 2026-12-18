#ifndef CXXSPL_CONTEXT_HPP
#define CXXSPL_CONTEXT_HPP

#include <array>
#include <cstddef>
#include <memory>
#include <string_view>
#include <tuple>
#include <utility>

#include <cxxspl/detail/fixed_string.hpp>

namespace cxxspl
{

namespace detail
{

inline constexpr std::size_t npos = static_cast<std::size_t>(-1);

// Result of an earlier stage marked keep; points into the running pipe frame
template<fixed_string Key, class T>
struct slot
{
  static constexpr auto key = Key;
  using type = T;

  const T * value;
};

template<fixed_string Key, class... Slots>
consteval std::size_t slot_index()
{
  const std::array<std::string_view, sizeof...(Slots)> keys{Slots::key.view()...};
  for (std::size_t i = 0; i < keys.size(); ++i)
    if (keys[i] == Key.view())
      return i;
  return npos;
}

struct missing_slot {};

} // namespace detail

template<class Session, class... Slots>
class context;

// Context of a single stage without kept results; every stage context converts to context<Session> &
template<class Session>
class context<Session>
{
public:
  constexpr context(
    Session & session,
    std::string_view pipe,
    std::string_view stage,
    std::size_t index,
    std::tuple<> = {}) noexcept :
    m_session(std::addressof(session)),
    m_pipe(pipe),
    m_stage(stage),
    m_index(index)
  {}

  context(const context &) = delete;
  context & operator =(const context &) = delete;

  constexpr Session & session() const noexcept { return *m_session; }

  constexpr std::string_view pipe_name() const noexcept { return m_pipe; }
  constexpr std::string_view stage_name() const noexcept { return m_stage; }
  constexpr std::size_t stage_index() const noexcept { return m_index; }

  template<detail::fixed_string Key>
  constexpr detail::missing_slot kept() const noexcept
  {
    static_assert(detail::slot_index<Key>() != detail::npos,
      "cxxspl: kept<Key>: no earlier stage with this name is marked keep "
      "(or ctx is taken as context<Session> &; take it as auto & to see kept results)");
    return {};
  }

private:
  Session * m_session;
  std::string_view m_pipe;
  std::string_view m_stage;
  std::size_t m_index;
};

// Context of a stage that runs after keep stages: also sees their results
template<class Session, class... Slots>
class context : public context<Session>
{
public:
  constexpr context(
    Session & session,
    std::string_view pipe,
    std::string_view stage,
    std::size_t index,
    std::tuple<Slots...> slots) noexcept :
    context<Session>(session, pipe, stage, index),
    m_slots(slots)
  {}

  template<detail::fixed_string Key>
  constexpr decltype(auto) kept() const noexcept
  {
    constexpr auto i = detail::slot_index<Key, Slots...>();
    if constexpr (i != detail::npos)
      return std::as_const(*std::get<i>(m_slots).value);
    else
      return context<Session>::template kept<Key>();
  }

private:
  std::tuple<Slots...> m_slots;
};

template<detail::fixed_string Key, class Context>
constexpr decltype(auto) kept(const Context & ctx) noexcept
{
  return ctx.template kept<Key>();
}

} // namespace cxxspl

#endif // CXXSPL_CONTEXT_HPP
