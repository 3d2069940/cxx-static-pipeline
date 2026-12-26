// expect: the value already has a keep_as name
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe(
    [](int x) { return x; } | cxxspl::keep_as<"a"> | cxxspl::keep_as<"b">
  )
    .run(1);
}
