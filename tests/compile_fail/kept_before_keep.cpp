// expect: no earlier stage with this name is marked keep
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  // "b" is kept, but "a" runs before it and cannot see it
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](auto & ctx) { return cxxspl::kept<"b">(ctx); }),
    cxxspl::stage<"b">([](int x, auto &) { return x; }) | cxxspl::keep
  );

  Session session;
  pipe.run(session);
}
