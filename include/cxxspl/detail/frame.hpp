#ifndef CXXSPL_DETAIL_FRAME_HPP
#define CXXSPL_DETAIL_FRAME_HPP

#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include <cxxspl/detail/type_list.hpp>

namespace cxxspl::detail
{

// Memory of one run. Place 0 is the input of the pipe, then come the results of
// the stages. Error is what the pipe returns if it fails.
//
// Values that are not kept alternate between two buffers: a stage reads one and
// writes the other. So the size depends on the largest values, not on the
// number of stages
template <class Error, class Values>
class frame;

template <class Error, class... Values>
class frame<Error, type_list<Values...>>
{
public:

  template <std::size_t Place>
  constexpr auto & get()
  {
    if constexpr (keep<Place>)
    {
      return *std::get<Place>(m_kept);
    }
    else
    {
      return *std::get_if<Place + 1>(&std::get<Place % 2>(m_buffers));
    }
  }

  template <std::size_t Place, class... Args>
  constexpr void put(Args &&... args)
  {
    if constexpr (keep<Place>)
    {
      std::get<Place>(m_kept).emplace(std::forward<Args>(args)...);
    }
    else
    {
      std::get<Place % 2>(m_buffers).template emplace<Place + 1>(
        std::forward<Args>(args)...
      );
    }
  }

  // Destroys a value that nobody can read any more
  template <std::size_t Place>
  constexpr void drop()
  {
    if constexpr (!keep<Place>)
    {
      std::get<Place % 2>(m_buffers).template emplace<0>();
    }
  }

  template <class E>
  constexpr void fail(E && error)
  {
    if constexpr (std::is_same_v<E, Error>)
    {
      m_error.emplace(std::move(error));
    }
    else
    {
      m_error.emplace(std::in_place_type<E>, std::move(error));
    }
  }

  constexpr Error & error()
  {
    return *m_error;
  }

private:

  template <std::size_t Place>
  static constexpr bool keep =
    std::tuple_element_t<Place, std::tuple<Values...>>::keep;

  // Alternative Place + 1 belongs to the value at Place, 0 means empty
  template <std::size_t Side, std::size_t... Place>
  static auto make_buffer(std::index_sequence<Place...>) -> std::variant<
    std::monostate,
    std::conditional_t<
      !Values::keep && (Place % 2) == Side,
      typename Values::stored,
      std::monostate>...>;

  template <std::size_t Side>
  using buffer =
    decltype(make_buffer<Side>(std::index_sequence_for<Values...>{}));

  std::tuple<buffer<0>, buffer<1>> m_buffers;

  std::tuple<std::conditional_t<
    Values::keep,
    std::optional<typename Values::stored>,
    std::monostate>...>
    m_kept;

  std::optional<Error> m_error;
};

} // namespace cxxspl::detail

#endif // CXXSPL_DETAIL_FRAME_HPP
