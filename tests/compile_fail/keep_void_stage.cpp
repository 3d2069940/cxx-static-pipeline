// expect: keep_as is applied to a stage that returns no value
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe([](int) {} | cxxspl::keep_as<"nothing">).run(1);
}
