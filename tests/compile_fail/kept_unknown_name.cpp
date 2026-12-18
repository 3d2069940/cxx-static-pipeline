// expect: no earlier stage with this name is marked keep
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](auto &) { return 1; }) | cxxspl::keep,
    cxxspl::stage<"b">([](int, auto & ctx) { return cxxspl::kept<"missing">(ctx); })
  );

  Session session;
  pipe.run(session);
}
