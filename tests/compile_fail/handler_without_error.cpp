// expect: error handler accepts none of the errors
#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe(
    [](int x) { return x; },
    cxxspl::on_error([](int) { return 0; })
  ).run(1);
}
