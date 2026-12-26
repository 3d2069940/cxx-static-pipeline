// expect: on_error must return the value of the stage before it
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
    cxxspl::on_error([](failure) { return "text"; })
  ).run(1);
}
