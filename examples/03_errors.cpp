// Error channel: stages return std::expected / std::optional, run returns std::expected<R, failure<E>>
#include <charconv>
#include <expected>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

#include <cxxspl/cxxspl.hpp>

struct Session {};

struct parse_error
{
  std::string text;
};

struct range_error
{
  int value;
};

template<class... Fs>
struct overloaded : Fs... { using Fs::operator()...; };

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"parse">([](std::string_view text, auto &) -> std::expected<int, parse_error> {
      int value = 0;
      const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
      if (ec != std::errc{} || end != text.data() + text.size())
        return std::unexpected(parse_error{std::string(text)});
      return value;
    }),

    cxxspl::stage<"check">([](int value, auto &) -> std::expected<int, range_error> {
      if (value < 0 || value > 100)
        return std::unexpected(range_error{value});
      return value;
    }),

    // An empty optional is reported as cxxspl::no_value
    cxxspl::stage<"halve">([](int value, auto &) -> std::optional<int> {
      if (value % 2 != 0)
        return std::nullopt;
      return value / 2;
    })
  );

  // Different error types are collected into a variant in stage order
  using Error = std::variant<parse_error, range_error, cxxspl::no_value>;

  for (std::string_view input : {"42", "abc", "500", "7"})
  {
    auto session = Session{};
    const auto result = pipe.run(input, session);

    static_assert(std::is_same_v<std::remove_const_t<decltype(result)>,
                                 std::expected<int, cxxspl::failure<Error>>>);

    std::cout << input << " -> ";
    if (result)
    {
      std::cout << *result << '\n';
      continue;
    }

    std::cout << "failed at '" << result.error().stage_name << "': ";
    std::visit(overloaded{
      [](const parse_error & e) { std::cout << "not a number: " << e.text << '\n'; },
      [](const range_error & e) { std::cout << "out of range: " << e.value << '\n'; },
      [](cxxspl::no_value) { std::cout << "odd value\n"; },
    }, result.error().error);
  }

  // A pipe without fallible stages returns its value directly
  auto plain = cxxspl::pipe(cxxspl::stage([](int x, auto &) { return x * 2; }));
  auto session = Session{};
  static_assert(std::is_same_v<decltype(plain.run(1, session)), int>);
  std::cout << "plain: " << plain.run(21, session) << '\n';
}
