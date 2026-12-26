#ifndef CXXSPL_DETAIL_STATE_HPP
#define CXXSPL_DETAIL_STATE_HPP

#include <cstddef>
#include <type_traits>

#include <cxxspl/context.hpp>
#include <cxxspl/detail/common.hpp>
#include <cxxspl/detail/fixed_string.hpp>
#include <cxxspl/detail/type_list.hpp>

// What is known at compile time between two stages

namespace cxxspl::detail
{

// The input of the pipe. It outlives the pipe, so the frame holds only a
// pointer. Passed on as is, even if it is an expected
template <class In>
struct pipe_input
{
  using stored = std::remove_reference_t<In> *;
  using args   = std::conditional_t<
    std::is_same_v<std::remove_cvref_t<In>, nothing>,
    type_list<>,
    type_list<In &&>>;

  static constexpr std::size_t place = 0;
  static constexpr bool        keep  = false;

  static constexpr auto & read(stored & input)
  {
    return *input;
  }
};

// The result of a stage
template <std::size_t Place, class T, fixed_string Key>
struct stage_value
{
  using stored    = T;
  using kept_slot = slot<Key, T, Place>;

  static constexpr std::size_t place = Place;
  static constexpr bool        keep  = !Key.view().empty();

  using args = std::conditional_t<
    std::is_same_v<T, nothing>,
    type_list<>,
    std::conditional_t<keep, type_list<const T &>, type_list<T &&>>>;

  static constexpr auto & read(stored & value)
  {
    return value;
  }
};

// Errors: what the last called stage can fail with, without the errors that are
// already handled. A handler works with them only
template <
  class Value,
  class Ctx,
  class FailedCtx = Ctx,
  class Errors    = type_list<>,
  class Left      = type_list<>>
struct state
{
  using value          = Value;     // what the next stage gets
  using context        = Ctx;       // its context
  using failed_context = FailedCtx; // the context of the last called stage
  using errors         = Errors;

  // All the errors that leave the pipe, if this is its end
  using left = merge_unique_t<Left, Errors>;

  template <class NewErrors>
  using with_errors = state<Value, Ctx, FailedCtx, NewErrors, Left>;
};

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_STATE_HPP
