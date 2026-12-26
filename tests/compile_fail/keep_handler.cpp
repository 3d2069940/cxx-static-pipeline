// expect: keep_as goes after the stage that returns the value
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
    cxxspl::on_error([](failure) { return 0; }) | cxxspl::keep_as<"x">
  )
    .run(1);
}
