
#ifndef __CXXSTP_FLOW_HPP__
#define __CXXSTP_FLOW_HPP__

#include "cxxstp/utils/type_traits.hpp"

namespace cxxstp
{

namespace impl
{

template<class ...>
class flow_impl;

template<class Context, class T>
class flow_impl<Context, T>
{
public:

  using input_type  = type_traits::to_input_type_t<T>;
  using output_type = type_traits::to_output_type_t<T>;

  constexpr flow_impl(Context & context, T && unit) /*noexcept*/ :
    m_context(context),
    m_unit(std::forward<T>(unit))
  {

  }

  template<class In = input_type, class Out = output_type>
  requires ( std::is_void_v<In> )
  constexpr auto execute() /* noexcept */
  {
    if constexpr (std::is_void_v<Out> == false)
    {
      return m_unit.execute();
    }
    m_unit.execute();
  }

  template<class In = input_type, class Out = output_type>
  requires ( std::is_void_v<In> == false )
  constexpr auto execute(In & input) /* noexcept */
  {
    if constexpr (std::is_void_v<Out> == false)
    {
      return m_unit.execute(input);
    }
    m_unit.execute(input);
  }

private:

  Context & m_context;
  T         m_unit;

};

template<class Context, class T, class ...Ts>
class flow_impl<Context, T, Ts...>
{
public:

  using input_type  = type_traits::to_input_type_t<T>;
  using output_type = type_traits::to_output_type_t<Ts...>;

  using flow_type   = flow_impl<Context, Ts...>;

  flow_impl(Context & context, T && unit, Ts && ...units) :
    m_context(context),
    m_unit(std::forward<T>(unit)),
    m_next(context, std::forward<Ts>(units)...)
  {
  }

  template
  <
    class In  = input_type,
    class Out = output_type
  >
  requires ( std::is_void_v<In> )
  constexpr auto execute() /* noexcept */
  {
    using Temp = type_traits::to_output_type_t<T>;

    if constexpr (std::is_void_v<Temp>)
    {
      m_unit.execute();

      if constexpr (std::is_void_v<Out> == false)
        return m_next.execute();

      m_next.execute();
      return;
    }
    Temp & temp = m_context.emplace(m_unit.execute());

    if constexpr (std::is_void_v<Out> == false)
      return m_next.execute(temp);

    m_next.execute(temp);
  }

  template
  <
    class In  = input_type,
    class Out = output_type
  >
  requires ( std::is_void_v<In> == false )
  constexpr auto execute(In & input) /* noexcept */
  {
    using Temp = type_traits::to_output_type_t<T>;

    if constexpr (std::is_void_v<Temp>)
    {
      m_unit.execute(input);

      if constexpr (std::is_void_v<Out> == false)
      {
        return m_context.emplace(m_next.execute());
      }
      m_next.execute();
      return;
    }
    Temp & temp = m_context.emplace(m_unit.execute(input));

    if constexpr (std::is_void_v<Out> == false)
    {
      return m_next.execute(temp);
    }
    m_next.execute(temp);
  }

private:

  Context & m_context;
  T         m_unit;
  flow_type m_next;

}; // class flow_impl

} // namespace impl

template<class Context, class ...Ts>
using flow = impl::flow_impl<Context, Ts...>;

} // namespace cxxstp

#endif // __CXXSTP_FLOW_HPP__
