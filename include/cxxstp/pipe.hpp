
#ifndef __CXXSTP_PIPE_HPP__
#define __CXXSTP_PIPE_HPP__

#include <functional>
#include <type_traits>

#include "cxxstp/utils/flow.hpp"
#include "cxxstp/utils/context.hpp"

namespace cxxstp
{

namespace impl
{

using namespace ::cxxstp::type_traits;

template<class ...Units>
class pipe_fallback_impl;

template<class ...Units>
class pipe_impl
{
public:

  using input_type   = to_input_type_t<Units...>;
  using output_type  = to_output_type_t<Units...>;

  using context_type = context<Units...>;
  using flow_type    = flow<context_type, Units...>;

  constexpr pipe_impl() = delete;

  constexpr pipe_impl(Units && ...u) noexcept :
    m_flow(m_context, std::forward<Units>(u)...)
  {
  }

  template<class In = input_type, class Out = output_type>
  requires ( std::is_void_v<In> )
  constexpr auto execute() noexcept
  {
    if constexpr (std::is_void_v<Out> == false)
    {
      return m_flow.execute();
    }
    m_flow.execute();
  }

  template<class In = input_type, class Out = output_type>
  requires ( std::is_void_v<In> == false )
  constexpr auto execute(In & input) noexcept
  {
    if constexpr (std::is_void_v<Out> == false)
    {
      return m_flow.execute(input);
    }
    m_flow.execute(input);
  }

  template<class Func>
  requires ( std::is_nothrow_invocable_r_v<void, Func> )
  constexpr pipe_fallback_impl<Units...> set_on_fallback(Func on_fallback) && noexcept
  {
    return pipe_fallback_impl<Units...>(on_fallback, std::move(*this));
  }

private:

  context_type m_context;
  flow_type    m_flow;

}; // class pipe

template<class ...Units>
class pipe_fallback_impl
{
public:
  
  using pipe_type = pipe_impl<Units...>;

  using input_type  = pipe_type::input_type;
  using output_type = pipe_type::output_type;

  using fallback_fn = std::function<void()>;

  /**
   * @note 
   */
  constexpr pipe_fallback_impl() = delete;

  constexpr pipe_fallback_impl(Units && ...unit) = delete;

  /**
   * @note not constexpr because std::function has no constexpr-marked costructors
   */
  template<class Func>
  requires ( std::is_nothrow_invocable_r_v<void, Func> )
  constexpr pipe_fallback_impl(Func on_fallback, pipe_type && pipe) noexcept :
    m_on_fallback(on_fallback),
    m_pipe(std::forward<pipe_impl<Units...>>(pipe))
  {
  }

  template<class In = input_type, class Out = output_type>
  requires ( std::is_void_v<In> )
  Out execute() noexcept
  {
    if constexpr (std::is_void_v<output_type> == false)
    {
      return m_pipe.execute();
    }
    m_pipe.execute();
  }

  template<class In  = input_type, class Out = output_type>
  requires ( std::is_void_v<In> == false )
  Out execute(In & input) noexcept
  {
    if constexpr (std::is_void_v<output_type> == false)
    {
      return m_pipe.execute(input);
    }
    m_pipe.execute(input);
  }

private:

  pipe_type   m_pipe;
  fallback_fn m_on_fallback;

}; // class pipe_fallback_impl

} // namespace impl

template<class ...Units>
requires ( type_traits::is_pipeline_sequence<Units...> )
using pipe = impl::pipe_impl<Units...>;

} // namespace cxxstp

#endif // __CXXSTP_PIPE_HPP__
