// expect: pipe must contain at least one stage
#include <cxxspl/cxxspl.hpp>

int main()
{
  auto pipe = cxxspl::pipe();
  (void)pipe;
}
