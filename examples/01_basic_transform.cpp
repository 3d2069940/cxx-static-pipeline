// Plain functions and lambdas chained into one pipe
#include <format>
#include <print>
#include <string>

#include <cxxspl/cxxspl.hpp>

int square(int x)
{
  return x * x;
}

int main()
{
  const auto pipe = cxxspl::pipe(
    [](const std::string & text) { return std::stoi(text); },
    square,
    [](int x) { return std::format("result: {}", x); }
  );
  std::print("{}\n", pipe.run(std::string("12")));
}
