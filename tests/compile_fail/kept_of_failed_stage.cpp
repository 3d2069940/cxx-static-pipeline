// expect: there is no such value here
#include <expected>

#include <cxxspl/cxxspl.hpp>

struct failure
{
};

std::expected<int, failure> may_fail(int x)
{
  return x;
}

int main()
{
  cxxspl::pipe(
    may_fail | cxxspl::keep_as<"x">,
    cxxspl::on_error([](failure, auto & ctx) { return cxxspl::kept<"x">(ctx); })
  ).run(1);
}
