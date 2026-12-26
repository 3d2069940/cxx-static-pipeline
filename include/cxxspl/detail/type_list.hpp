#ifndef CXXSPL_DETAIL_TYPE_LIST_HPP
#define CXXSPL_DETAIL_TYPE_LIST_HPP

#include <type_traits>

namespace cxxspl::detail
{

template <class...>
struct type_list
{
};

// Joins the lists, leaving the first of equal types
template <class Out, class... Lists>
struct merge_unique
{
  using type = Out;
};

template <class... Out, class T, class... Ts, class... Lists>
struct merge_unique<type_list<Out...>, type_list<T, Ts...>, Lists...>
{
  using next = std::conditional_t<
    (std::is_same_v<T, Out> || ...),
    type_list<Out...>,
    type_list<Out..., T>>;

  using type = typename merge_unique<next, type_list<Ts...>, Lists...>::type;
};

template <class... Out, class... Lists>
struct merge_unique<type_list<Out...>, type_list<>, Lists...>
{
  using type = typename merge_unique<type_list<Out...>, Lists...>::type;
};

template <class... Lists>
using merge_unique_t = typename merge_unique<type_list<>, Lists...>::type;

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_TYPE_LIST_HPP
