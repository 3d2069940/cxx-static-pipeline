// expect: stage cannot be invoked with
#include <string>

#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](int x, auto &) { return x; })
  );

  static_assert(pipe.check<Session, std::string>());
}
