// expect: then and else must be callables or stages without keep
#include <cxxspl/cxxspl.hpp>

int main()
{
  auto stage = cxxspl::branch(
    [](const int &) { return true; },
    cxxspl::stage<"then">([](int x, auto &) { return x; }) | cxxspl::keep,
    [](int x, auto &) { return x; });
  (void)stage;
}
