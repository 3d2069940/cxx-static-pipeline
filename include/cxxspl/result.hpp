#ifndef CXXSPL_RESULT_HPP
#define CXXSPL_RESULT_HPP

#include <cstddef>
#include <expected>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace cxxspl
{

// Error reported for a stage that returned an empty std::optional
struct no_value {};

template<class E>
struct failure
{
  std::size_t stage_index;
  std::string_view stage_name;
  E error;
};

namespace detail
{

template<class...>
struct type_list {};

// Splits a stage result into the value passed on and the error that stops the pipe
template<class R>
struct outcome
{
  using value = R;
  using error = void;

  static constexpr bool fallible = false;

  static constexpr auto & value_of(auto & r) noexcept { return r; }
};

template<class T, class E>
struct outcome<std::expected<T, E>>
{
  using value = T;
  using error = E;
  static constexpr bool fallible = true;

  static constexpr decltype(auto) value_of(auto & r) noexcept { return *r; }
  static constexpr E && error_of(auto & r) noexcept { return std::move(r).error(); }
};

template<class T>
struct outcome<std::optional<T>>
{
  using value = T;
  using error = no_value;
  static constexpr bool fallible = true;

  static constexpr T & value_of(std::optional<T> & r) noexcept { return *r; }
  static constexpr no_value error_of(std::optional<T> &) noexcept { return {}; }
};

template<class List, class T>
struct push_unique;

template<class... Ts, class T>
struct push_unique<type_list<Ts...>, T>
{
  using type = std::conditional_t<
    (std::is_same_v<Ts, T> || ...), type_list<Ts...>, type_list<Ts..., T>>;
};

template<class List, class T>
using push_unique_t = typename push_unique<List, T>::type;

template<class List, class From>
struct push_all { using type = List; };

template<class List, class T, class... Ts>
struct push_all<List, type_list<T, Ts...>> : push_all<push_unique_t<List, T>, type_list<Ts...>> {};

template<class List, class From>
using push_all_t = typename push_all<List, From>::type;

template<class Errors>
struct pipe_error;

template<>
struct pipe_error<type_list<>> { using type = void; };

template<class E>
struct pipe_error<type_list<E>> { using type = E; };

template<class E1, class E2, class... Es>
struct pipe_error<type_list<E1, E2, Es...>> { using type = std::variant<E1, E2, Es...>; };

template<class Value, class Error>
struct run_result { using type = std::expected<Value, failure<Error>>; };

// A pipe without fallible stages returns its value directly
template<class Value>
struct run_result<Value, void> { using type = Value; };

template<class... Ts>
struct first_or_void { using type = void; };

template<class T, class... Ts>
struct first_or_void<T, Ts...> { using type = T; };

template<class... Ts>
using first_or_void_t = typename first_or_void<Ts...>::type;

// A stop_if value must become the pipe output; a bool stop fits only a pipe without output
template<class Output, class Stop>
inline constexpr bool stop_fits =
  std::is_void_v<Output> ? std::is_void_v<Stop> : std::is_convertible_v<Stop, Output>;

} // namespace detail

} // namespace cxxspl

#endif // CXXSPL_RESULT_HPP
