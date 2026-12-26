#ifndef CXXSPL_DETAIL_PROBLEM_HPP
#define CXXSPL_DETAIL_PROBLEM_HPP

#include <cstddef>
#include <type_traits>

#include <cxxspl/detail/fixed_string.hpp>

// What is wrong with a stage. The type gets into the message of static_assert
// in run: I is the index of the stage, Name is its name

namespace cxxspl::detail
{

enum class problem
{
  not_callable,
  not_const,
  ambiguous,
  void_keep,
  unused_handler,
  bad_handler
};

struct any_problem
{
};

template <problem P>
struct problem_is : any_problem
{
};

template <std::size_t I, fixed_string Name, class Input, class Fn>
struct broken_at : problem_is<problem::not_callable>
{
};

template <std::size_t I, fixed_string Name, class Fn>
struct not_const_at : problem_is<problem::not_const>
{
};

template <std::size_t I, fixed_string Name, class Fn>
struct ambiguous_at : problem_is<problem::ambiguous>
{
};

template <std::size_t I, fixed_string Name>
struct void_keep_at : problem_is<problem::void_keep>
{
};

template <std::size_t I, fixed_string Name, class Errors, class Fn>
struct unused_handler_at : problem_is<problem::unused_handler>
{
};

template <std::size_t I, fixed_string Name, class Returned, class Value>
struct bad_handler_at : problem_is<problem::bad_handler>
{
};

template <class T, problem P>
inline constexpr bool free_of = !std::is_base_of_v<problem_is<P>, T>;

template <class T>
inline constexpr bool valid = !std::is_base_of_v<any_problem, T>;

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_PROBLEM_HPP
