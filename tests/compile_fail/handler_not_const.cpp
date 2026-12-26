// expect: stage must be callable as const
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
    cxxspl::on_error([calls = 0](failure) mutable { return ++calls; })
  ).run(1);
}
