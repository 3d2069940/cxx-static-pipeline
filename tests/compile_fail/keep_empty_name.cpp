// expect: keep_as requires a name
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe([](int x) { return x; } | cxxspl::keep_as<"">).run(1);
}
