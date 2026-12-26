// expect: error handler accepts none of the errors of the stage before it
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
    [](int x) { return x; },
    cxxspl::on_error([](failure) { return 0; })
  ).run(1);
}
