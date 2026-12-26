// expect: no stage keeps a value with this name
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe(
    [](int x) { return x; } | cxxspl::keep_as<"value">,
    [](int x, auto & ctx) { return x + cxxspl::kept<"valeu">(ctx); }
  ).run(1);
}
