// expect: keep is applied to a stage that returns no value
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](auto &) {}) | cxxspl::keep,
    cxxspl::stage<"b">([](auto &) {})
  );

  Session session;
  pipe.run(session);
}
