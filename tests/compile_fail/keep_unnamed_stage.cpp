// expect: keep requires a named stage
#include <cxxspl/cxxspl.hpp>

int main()
{
  auto stage = cxxspl::stage([](auto &) { return 1; }) | cxxspl::keep;
  (void)stage;
}
