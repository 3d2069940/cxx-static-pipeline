// Stages return std::expected, the pipe collects their errors by itself
#include <expected>
#include <iostream>
#include <string>
#include <string_view>
#include <variant>

#include <cxxspl/cxxspl.hpp>

struct not_a_number
{
  std::string text;
};

struct division_by_zero
{
};

std::expected<int, not_a_number> parse(const std::string & text)
{
  if (text.empty() || text.find_first_not_of("0123456789") != text.npos)
  {
    return std::unexpected(not_a_number{text});
  }
  return std::stoi(text);
}

std::expected<int, division_by_zero> divide(int x)
{
  if (x == 0)
  {
    return std::unexpected(division_by_zero{});
  }
  return 100 / x;
}

// Where it happened is known at run time, so the session is told
struct Session
{
  void on_failure(const cxxspl::location & at, const auto &)
  {
    std::cout << at.pipe << ", stage " << at.index << " (" << at.stage << "): ";
  }
};

struct describe
{
  std::string operator()(const not_a_number & e) const
  {
    return "'" + e.text + "' is not a number";
  }
  std::string operator()(const division_by_zero &) const
  {
    return "division by zero";
  }
};

int main()
{
  const auto pipe = cxxspl::pipe<"calc", Session>(
    cxxspl::stage<"parse">(parse),
    cxxspl::stage<"divide">(divide)
  );

  Session session;
  for (const std::string text : {"5", "0", "five"})
  {
    // std::expected<int, std::variant<not_a_number, division_by_zero>>
    const auto result = pipe.run(text, session);

    if (result)
    {
      std::cout << *result << '\n';
    }
    else
    {
      std::cout << std::visit(describe{}, result.error()) << '\n';
    }
  }
}
