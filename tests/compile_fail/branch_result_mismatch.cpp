// expect: then and else stages must return the same type
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::branch(
      [](const int &) { return true; },
      [](int x, auto &) { return x; },
      [](int, auto &) { return 1.0; })
  );

  Session session;
  pipe.run(1, session);
}
