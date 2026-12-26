// expect: stage can be called both with and without ctx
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
    cxxspl::on_error([](failure, auto &&...) { return 0; })
  ).run(1);
}
