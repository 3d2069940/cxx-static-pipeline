// expect: there is no such value here
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe(
    [](int x, auto & ctx) { return x + cxxspl::kept<"later">(ctx); },
    [](int x) { return x; } | cxxspl::keep_as<"later">
  )
    .run(1);
}
