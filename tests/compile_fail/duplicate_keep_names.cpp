// expect: keep_as names must be unique inside a pipe
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe(
    [](int x) { return x; } | cxxspl::keep_as<"same">,
    [](int x) { return x; } | cxxspl::keep_as<"same">
  )
    .run(1);
}
