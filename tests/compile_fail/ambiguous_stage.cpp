// expect: stage can be called both with and without ctx
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe([](int x, auto &&...) { return x; }).run(1);
}
