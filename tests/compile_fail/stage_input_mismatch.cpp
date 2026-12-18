// expect: stage cannot be invoked with
#include <string>

#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](auto &) { return 1; }),
    cxxspl::stage<"b">([](const std::string &, auto &) {})
  );

  Session session;
  pipe.run(session);
}
