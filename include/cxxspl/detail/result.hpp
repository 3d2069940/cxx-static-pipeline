#ifndef CXXSPL_DETAIL_RESULT_HPP
#define CXXSPL_DETAIL_RESULT_HPP

#include <expected>
#include <variant>

#include <cxxspl/detail/common.hpp>
#include <cxxspl/detail/type_list.hpp>

namespace cxxspl::detail
{

// Alternatives of a variant are separate errors: a nested pipe returns its
// errors this way
template <class E>
struct error_list
{
  using type = type_list<E>;
};

template <class... E>
struct error_list<std::variant<E...>>
{
  using type = type_list<E...>;
};

// Calls f with the error, that is, with the alternative a variant holds
template <class E>
constexpr bool visit_error(E & error, auto f)
{
  return f(error);
}

template <class... E>
constexpr bool visit_error(std::variant<E...> & error, auto f)
{
  return std::visit(f, error);
}

// What a stage returned
template <class R>
struct outcome
{
  using value  = wrap_void<R>;
  using errors = type_list<>;

  static constexpr bool fallible = false;
};

template <class T, class E>
struct outcome<std::expected<T, E>>
{
  using value  = wrap_void<T>;
  using errors = typename error_list<E>::type;

  static constexpr bool fallible = true;
};

// The error run returns, nothing if it cannot fail
template <class Errors>
struct run_error;

template <>
struct run_error<type_list<>>
{
  using type = nothing;
};

template <class E>
struct run_error<type_list<E>>
{
  using type = E;
};

template <class E1, class E2, class... Es>
struct run_error<type_list<E1, E2, Es...>>
{
  using type = std::variant<E1, E2, Es...>;
};

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_RESULT_HPP
