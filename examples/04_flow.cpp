// Control flow: fail_if, stop_if and branch
#include <iostream>
#include <optional>
#include <string>

#include <cxxspl/cxxspl.hpp>

struct Session
{
  bool cache_hit = false;
};

int main()
{
  auto pipe = cxxspl::pipe(
    // optional<E>: a value fails the pipe
    cxxspl::fail_if<"validate">([](const int & n) -> std::optional<std::string> {
      if (n < 0)
        return "negative input";
      return std::nullopt;
    }),

    // optional<R>: a value finishes the pipe early with R; the predicate may take the context
    cxxspl::stop_if<"cache">([](const int &, auto & ctx) -> std::optional<std::string> {
      if (ctx.session().cache_hit)
        return "cached";
      return std::nullopt;
    }),

    // Both branches get (in, ctx) and must return the same type
    cxxspl::branch<"parity">(
      [](const int & n) { return n % 2 == 0; },
      cxxspl::stage([](int n, auto &) { return std::to_string(n) + " is even"; }),
      [](int n, auto &) { return std::to_string(n) + " is odd"; })
  );

  auto print = [](const auto & result) {
    if (result)
      std::cout << *result << '\n';
    else
      std::cout << "failed at '" << result.error().stage_name << "': " << result.error().error << '\n';
  };

  auto session = Session{};
  print(pipe.run(4, session));
  print(pipe.run(7, session));
  print(pipe.run(-1, session));

  session.cache_hit = true;
  print(pipe.run(4, session));

  // bool stop_if is allowed only in a pipe without output
  int steps = 0;
  auto side_effects = cxxspl::pipe(
    cxxspl::stage([&](auto &) { ++steps; }),
    cxxspl::stop_if([](auto & ctx) { return ctx.session().cache_hit; }),
    cxxspl::stage([&](auto &) { ++steps; })
  );
  side_effects.run(session);
  std::cout << "steps: " << steps << '\n';
}
