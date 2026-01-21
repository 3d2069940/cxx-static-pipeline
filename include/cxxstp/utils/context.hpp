
#ifndef __CXXSTP_CONTEXT_HPP__
#define __CXXSTP_CONTEXT_HPP__

#include <utility>
#include <algorithm>
#include <type_traits>

#include "cxxstp/utils/type_traits.hpp"

// TODO: benchmark context vs std::variant

namespace cxxstp
{

namespace impl
{

template<class ...Ts>
class context_impl
{
public:

  constexpr context_impl() noexcept :
    m_type_id(m_max_id),
    m_ptr(nullptr)
  {
  }

  template<class U>
  requires ( type_traits::has_type<std::decay_t<U>, Ts...> )
  explicit constexpr context_impl(U && u) noexcept :
    m_type_id(type_traits::type_index_v<U, Ts...>),
    m_ptr(create_at(m_storage, std::forward<U>(u)))
  {
  }

  template<class U, class ...Args>
  requires ( type_traits::has_type<U, Ts...> )
  constexpr context_impl(Args && ...args) noexcept :
    m_type_id(type_traits::type_index_v<U, Ts...>),
    m_ptr(create_at(m_storage, std::in_place_type<U>, std::forward<Args>(args)...))
  {
  }

  constexpr context_impl(const context_impl & rhs) noexcept 
  {
    //TODO: implement
  }

  constexpr context_impl(context_impl && rhs) noexcept
  {
    //TODO: implement
  }

  constexpr ~context_impl() noexcept
  {
    destroy();
  }

  constexpr context_impl & operator =(const context_impl & rhs) noexcept
  {
    //TODO: implement
  }

  constexpr context_impl & operator =(context_impl && rhs) noexcept
  {
    //TODO: implement
  }

  template<class U>
  requires ( type_traits::has_type<std::decay_t<U>, Ts...> )
  constexpr context_impl & operator =(U && value)
  {

  }

  template<class U>
  requires ( type_traits::has_type<std::decay_t<U>, Ts...> )
  constexpr U & emplace(U value) noexcept
  {
    using Value = std::decay_t<U>;

    destroy();

    Value * ptr = create_at(m_storage, std::forward<U>(value));

    m_type_id = type_traits::type_index_v<Value, Ts...>;
    m_ptr     = ptr;

    return *ptr;
  }

  template<class U>
  requires ( type_traits::has_type<U, Ts...> )
  constexpr U * get() noexcept
  {
    if (m_type_id != type_traits::type_index_v<U, Ts...>)
    {
      return nullptr;
    }
    return static_cast<U*>(m_ptr);
  }

  template<class U>
  requires ( type_traits::has_type<U, Ts...> )
  constexpr const U * get() const noexcept
  {
    if (m_type_id != type_traits::type_index_v<U, Ts...>)
    {
      return nullptr;
    }
    return static_cast<U*>(m_ptr);
  }

  constexpr std::size_t type_id() const noexcept
  {
    return m_type_id;
  }

  constexpr friend void swap(context_impl rhs)
  {
    using std::swap;

    //TODO: implement
  }

  constexpr static inline std::size_t max_type_id() noexcept
  {
    return m_max_id;
  }

private:

  alignas(std::max({alignof(Ts)...}))
  std::byte   m_storage[std::max({sizeof(Ts)...})];

  void      * m_ptr;
  std::size_t m_type_id;

  constexpr static inline std::size_t m_max_id = sizeof...(Ts) - 1;
  constexpr static inline std::size_t m_npos   = std::numeric_limits<std::size_t>::max();

  template<class Dest, class U>
  requires ( std::is_nothrow_move_constructible_v<U> )
  constexpr static U * create_at(Dest & dest, U && value) noexcept
  {
    auto ptr = std::construct_at(reinterpret_cast<U*>(dest), std::forward<U>(value));
    return std::launder(ptr);
  }

  template<class Dest, class U, class ...Args>
  requires ( std::is_nothrow_constructible_v<U, Args...> )
  constexpr static U * create_at(Dest & dest, std::in_place_type_t<U>, Args && ...args) noexcept
  {
    auto ptr = std::construct_at(reinterpret_cast<U*>(dest), std::forward<Args>(args)...);
    return std::launder<U*>(ptr);
  }

  constexpr void destroy() noexcept
  {
    using destroy_fn = void(*)(void*) noexcept;

    if (m_ptr == nullptr)
    {
      return;
    }

    constexpr destroy_fn dtors[] = 
    {
      [](void* ptr) noexcept { std::destroy_at<Ts>(static_cast<Ts*>(ptr)); }...
    };

    if (m_type_id < sizeof...(Ts))
    {
      dtors[m_type_id](m_ptr);
    }
    m_type_id = m_max_id;
  }

}; // class context_impl

} // namespace impl

namespace type_traits
{

namespace impl
{

template<class ...Ts>
struct to_context_impl
{
  using type = to_context_impl
  <
    uniquify_t
    <
      remove_void_t
      <
        to_input_type_t<Ts>...,
        to_output_type_t<Ts>...
      >
    >
  >::type;
};

template<class ...Ts>
struct to_context_impl<pack<Ts...>>
{
  using type = ::cxxstp::impl::context_impl<Ts...>;
};

} // namespace impl

template<class ...Ts>
using to_context_t = impl::to_context_impl<Ts...>::type;

} // namespace type_traits

template<class ...Ts>
using context = type_traits::to_context_t<Ts...>;

} // namespace cxxstp

#endif // __CXXSTP_CONTEXT_HPP__
