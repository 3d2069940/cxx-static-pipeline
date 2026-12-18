// expect: fail_if predicate must return std::optional<E>
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::fail_if([](const int &) { return true; })
  );

  Session session;
  pipe.run(1, session);
}
