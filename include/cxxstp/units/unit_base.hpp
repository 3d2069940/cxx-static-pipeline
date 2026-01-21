
#ifndef __CXXSTP_UNIT_BASE_HPP__
#define __CXXSTP_UNIT_BASE_HPP__

#include <type_traits>

namespace cxxstp
{

template<class In, class Out>
class unit_base
{
public:

  using input_type  = std::decay_t<In>;
  using output_type = std::decay_t<Out>;

  template<class I = input_type>
  requires ( std::is_void_v<I> )
  constexpr output_type execute() noexcept
  {
    static_assert(false, "You need to override `execute()` in derived class");
  };

  template<class I = input_type>
  requires ( std::is_void_v<I> == false)
  constexpr output_type execute(I &) noexcept
  {
    static_assert(false, "You need to override `execute(I &)` in derived class");
  }

  template<class I = input_type>
  requires ( std::is_void_v<I> == false )
  constexpr void on_start(const I &) const noexcept
  {
    static_assert(false, "You need to override `void on_start(const I &) const noexcept` in derived class");
  }

  template<class I = input_type>
  requires ( std::is_void_v<I> )
  constexpr void on_start() const noexcept
  {
    static_assert(false, "You need to override `void on_start() const noexcept` in derived class");
  }

  template<class O = output_type>
  requires ( std::is_void_v<O> == false )
  constexpr void on_exit(const O &) const noexcept
  {
    static_assert(false, "You need to override `void on_exit(const Out &) const noexcept in derived class");
  }

  template<class O = output_type>
  requires ( std::is_void_v<O> )
  constexpr void on_exit() const noexcept
  {
    static_assert(false, "You need to override `void on_exit() const noexcept` in derived class");
  }

}; // class unit_base

} // namespace cxxstp

#endif // __CXXSTP_UNIT_BASE_HPP__
