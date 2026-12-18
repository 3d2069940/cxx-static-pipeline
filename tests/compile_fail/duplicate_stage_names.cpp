// expect: stage names in a pipe must be unique
#include <cxxspl/cxxspl.hpp>

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](auto &) { return 1; }),
    cxxspl::stage<"a">([](int, auto &) {})
  );
  (void)pipe;
}
