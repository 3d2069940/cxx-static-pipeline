#ifndef CXXSPL_CONTEXT_HPP
#define CXXSPL_CONTEXT_HPP

#include <cstddef>
#include <string_view>
#include <type_traits>

#include <cxxspl/detail/fixed_string.hpp>
#include <cxxspl/detail/type_list.hpp>

#define CXXSPL_UNUSED [[maybe_unused]]

namespace cxxspl
{

struct location
{
  std::string_view pipe;
  std::string_view stage;
  std::size_t      index;
};

// What every stage can see. An error handler gets the context of the stage that
// has failed. Not a template on kept values, so a stage defined in a .cpp file
// can take context<Session> &
template <class Session>
class context
{
public:

  using context_tag = void;

  constexpr context(Session & session, const location & where)
    : m_session(session)
    , m_where(where)
  {
  }

  context(const context &)             = delete;
  context & operator=(const context &) = delete;

  constexpr Session & session() const
  {
    return m_session;
  }

  constexpr const location & where() const
  {
    return m_where;
  }

private:

  Session & m_session;
  location  m_where;
};

namespace detail
{

template <class T>
concept is_context = requires { typename T::context_tag; };

template <fixed_string Key>
struct key
{
};

// Points at a kept value. Place is its number in the frame
template <fixed_string Key, class T, std::size_t Place>
struct slot
{
  static constexpr std::size_t place = Place;

  const T * value;
};

template <fixed_string Key, class T, std::size_t Place>
constexpr const T & find_slot(const slot<Key, T, Place> & s)
{
  return *s.value;
}

template <fixed_string Key, class T>
concept has_slot = requires(const T & t) { find_slot<Key>(t); };

// Keys: all keep_as names of the pipe. Slots: the values that are already kept
template <class Session, class Keys, class... Slots>
class stage_context;

template <class Session, class... Keys, class... Slots>
class stage_context<Session, type_list<Keys...>, Slots...>
  : public context<Session>, public Slots...
{
public:

  template <class Slot>
  using with = stage_context<Session, type_list<Keys...>, Slots..., Slot>;

  constexpr stage_context(
    CXXSPL_UNUSED auto & frame,
    Session &            session,
    const location &     where
  )
    : context<Session>(session, where)
    , Slots{&frame.template get<Slots::place>()}...
  {
  }

  template <fixed_string Key>
  constexpr const auto & kept() const
  {
    if constexpr (has_slot<Key, stage_context>)
    {
      return find_slot<Key>(*this);
    }
    else
    {
      constexpr bool exists = (std::is_same_v<key<Key>, Keys> || ...);

      static_assert(
        !exists,
        "cxxspl: kept: there is no such value here: its stage has not run yet "
        "or has failed"
      );
      static_assert(
        exists,
        "cxxspl: kept: no stage keeps a value with this name"
      );
      return *this;
    }
  }
};

} // namespace detail

// The value of an earlier stage with keep_as<Key>; valid until the pipe returns
template <detail::fixed_string Key>
constexpr const auto & kept(const detail::is_context auto & ctx)
{
  return ctx.template kept<Key>();
}

} // namespace cxxspl

#undef CXXSPL_UNUSED

#endif // CXXSPL_CONTEXT_HPP
