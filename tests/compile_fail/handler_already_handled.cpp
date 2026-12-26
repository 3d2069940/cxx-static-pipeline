// expect: error handler accepts none of the errors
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
    may_fail,
    cxxspl::on_error([](failure) { return 0; }),
    cxxspl::on_error([](failure) { return 1; })
  ).run(1);
}
