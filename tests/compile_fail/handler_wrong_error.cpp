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
  cxxspl::pipe(may_fail, cxxspl::map_error([](int *) { return 0; })).run(1);
}
