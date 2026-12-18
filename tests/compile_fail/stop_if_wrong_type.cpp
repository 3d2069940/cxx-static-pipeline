// expect: stop_if must produce the pipe output type
#include <optional>
#include <string>

#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stop_if([](const int &) -> std::optional<std::string> { return std::nullopt; }),
    cxxspl::stage([](int x, auto &) { return x; })
  );

  Session session;
  pipe.run(1, session);
}
