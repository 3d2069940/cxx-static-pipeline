// expect: stop_if must produce the pipe output type
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  // A bool stop has no value to return from a pipe that produces int
  auto pipe = cxxspl::pipe(
    cxxspl::stop_if([](const int &) { return true; }),
    cxxspl::stage([](int x, auto &) { return x; })
  );

  Session session;
  pipe.run(1, session);
}
