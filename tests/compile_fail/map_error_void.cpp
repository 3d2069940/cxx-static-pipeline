// expect: map_error must return an error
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
  cxxspl::pipe(may_fail, cxxspl::map_error([](failure) {})).run(1);
}
