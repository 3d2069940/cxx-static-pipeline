
#ifndef __CXXSTP_TYPE_TRAITS_HPP__
#define __CXXSTP_TYPE_TRAITS_HPP__

#include <limits>
#include <cstddef>
#include <concepts>
#include <type_traits>

namespace cxxstp
{

namespace type_traits
{

namespace impl
{

template<class T, class ...Ts>
concept is_unique = (std::same_as<T, Ts> || ...) == false;

template<class ...>
struct pack { };

template<class T, class ...Ts>
struct add;

template<class T, class ...Ts>
using add_t = add<T, Ts...>::type;

template<class T>
struct add<T, pack<>>
{
  using type = pack<T>;
};

template<class T, class ...Ts>
struct add<T, pack<Ts...>>
{
  using type = pack<T, Ts...>;
};

template<class ...>
struct uniquify;

template<class ...Ts>
using uniquify_t = uniquify<Ts...>::type;

template<class T>
struct uniquify<T>
{
  using type = pack<T>;
};

template<class T, class ...Ts>
struct uniquify<T, Ts...>
{
  using type = std::conditional_t
  <
    is_unique<T, Ts...>,
    add_t<T, uniquify_t<Ts...>>,
    uniquify_t<Ts...>
  >;
}; // struct uniquify

template<class T, class ...Ts>
struct uniquify<pack<T, Ts...>>
{
  using type = uniquify_t<T, Ts...>;
};

template<class ...>
struct remove_type;

template<class U, class ...Ts>
using remove_type_t = remove_type<U, Ts...>::type;

template<class ...Ts>
using remove_void_t = remove_type<void, Ts...>::type;

template<class U, class T>
struct remove_type<U, T>
{
  using type = std::conditional_t
  <
    std::is_same_v<U, T>,
    pack<>,
    pack<T>
  >;
};

template<class U, class T, class ...Ts>
struct remove_type<U, T, Ts...>
{
  using type = std::conditional_t
  <
    std::is_same_v<U, T>,
    remove_type_t<U, Ts...>,
    add_t<T, remove_type_t<U, Ts...>>
  >;
};

} // namespace impl

template<class Unit, class ...Units>
struct to_input_type
{
  using type = std::decay_t<typename Unit::input_type>;
};

template<class ...Units>
using to_input_type_t = to_input_type<Units...>::type;

template<class Unit, class ...Units>
struct to_output_type
{
  using type = to_output_type<Units...>::type;
};

template<class Unit>
struct to_output_type<Unit>
{
  using type = std::decay_t<typename Unit::output_type>;
};

template<class ...Units>
using to_output_type_t = to_output_type<Units...>::type;

template<class T, class U>
concept same_io_type = std::same_as<to_output_type_t<T>, to_input_type_t<U>>;

template<class T>
concept has_hooks = requires (
  T t,
  const to_input_type<T>    & input,
  const to_output_type_t<T> & output
)
{
  { t.on_start(input) } -> std::same_as<void>;
  { t.on_exit(output) } -> std::same_as<void>;
};

template<class T>
concept has_execute_no_arg = requires (T t)
{
  { t.execute() } -> std::same_as<to_output_type_t<T>&>;
};

template<class T>
concept has_execute_with_arg = requires (T t, to_input_type_t<T> & input)
{
  { t.execute(input) } -> std::same_as<to_output_type_t<T>&>;
};

template<class T>
concept has_execute_method = has_execute_no_arg<T> || has_execute_with_arg<T>;

template<class T>
concept is_executable = requires (T t)
{
  has_hooks<T>;
  has_execute_method<T>;
};

template<class U, class ...Ts>
concept has_type = std::disjunction_v<std::is_same<U, Ts>...>;

template<class T>
concept is_value_type = std::negation_v
<
  std::disjunction
  <
    std::is_reference<T>, std::is_pointer<T>,  std::is_const<T>,
    std::is_volatile<T>,  std::is_void<T>,     std::is_array<T>,
    std::is_function<T>,  std::is_abstract<T>, std::is_member_pointer<T>
  >
>;

template<class T>
concept pipeline_unit = is_value_type<T> && is_executable<T>;

template<class In, class Unit>
concept has_same_input_type = std::same_as<In, to_input_type_t<Unit>>;

template<class Out, class Unit>
concept has_same_output_type = std::same_as<Out, to_output_type_t<Unit>>;

template<class In, class ...Units>
concept have_same_input_type = (has_same_input_type<In, Units> && ...);

template<class Out, class ...Units>
concept have_same_output_type = (has_same_output_type<Out, Units> && ...);

template<class ...Units> struct is_sequence_io_compatible;
template<>               struct is_sequence_io_compatible<>  : std::false_type { };
template<class T>        struct is_sequence_io_compatible<T> : std::true_type  { };

template<class T, class U, class ...Units>
struct is_sequence_io_compatible<T, U, Units...>
{
  static_assert(
    same_io_type<T, U>,
    "Pipeline I/O types mismatch. Consecutive element must have same connection type"
  );

  constexpr static inline bool value = is_sequence_io_compatible<U, Units...>::value;
};

template<class ...Units> struct all_pipeline_units;
template<>               struct all_pipeline_units<> : std::false_type { };

template<class T>
struct all_pipeline_units<T> : std::true_type
{
  static_assert(pipeline_unit<T>, "Unit type should be `executable` and `value_type`");
};

template<class T, class ...Units>
struct all_pipeline_units<T, Units...>
{
  static_assert(pipeline_unit<T>, "Unit type should be `executable` and `value_type`");

  constexpr static inline bool value = all_pipeline_units<Units...>::value;
};

template<class ...Units>
concept is_pipeline_sequence = std::conjunction_v
<
  std::conjunction<std::is_nothrow_move_constructible<Units>...>,
  std::conjunction<std::is_nothrow_destructible<Units>...>,
  is_sequence_io_compatible<Units...>,
  all_pipeline_units<Units...>
>;

template<class...>
struct type_index_impl;

template<class U>
struct type_index_impl<U>
{
  constexpr static inline std::size_t value = std::numeric_limits<std::size_t>::max();
};

template<class U, class T, class ...Ts>
struct type_index_impl<U, T, Ts...>
{
  constexpr static inline std::size_t value = (
    std::is_same_v<U, T>
    ? 0
    : type_index_impl<U, Ts...>::value >= sizeof...(Ts)
      ? std::numeric_limits<std::size_t>::max()
      : type_index_impl<U, Ts...>::value + 1
  );
};

template<class U, class ...Ts>
constexpr static inline std::size_t type_index_v = type_index_impl<U, Ts...>::value;

template<std::size_t, class...>
struct type_by_index;

template<class T, class ...Ts>
struct type_by_index<0, T, Ts...>
{
  using type = T;
};

template<std::size_t N, class T, class ...Ts>
struct type_by_index<N, T, Ts...>
{
  using type = type_by_index<N - 1, Ts...>::type;
};

template<std::size_t N, class ...Ts>
using type_by_index_t = type_by_index<N, Ts...>::type;

} // namespace type_traits

} // namespace cxxstp

#endif // __CXXSTP_TYPE_TRAITS_HPP__
