
#include <cstdio>
#include <expected>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

#include "cxxspl/cxxspl.hpp"

namespace
{

int failures = 0;

#define CHECK(...) \
  do { if (!(__VA_ARGS__)) { std::printf("%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #__VA_ARGS__); ++failures; } } while (0)

struct Session {};

// Counts owned resources like a std::string buffer: a moved-from object owns nothing
struct tracked
{
  static inline int alive = 0;

  bool owns = true;

  tracked() { ++alive; }
  tracked(const tracked & other) : owns(other.owns) { if (owns) ++alive; }
  tracked(tracked && other) noexcept : owns(std::exchange(other.owns, false)) {}
  ~tracked() { if (owns) --alive; }
};

void lvalue_stages()
{
  auto a = cxxspl::stage<"a">([](auto &) { return 1; });
  auto b = cxxspl::stage<"b">([](int x, auto &) { return x + 1; }) | cxxspl::keep;
  auto pipe = cxxspl::pipe(a, b);

  Session session;
  CHECK(pipe.run(session) == 2);
}

void plain_callables()
{
  auto pipe = cxxspl::pipe(
    [](int x, auto &) { return x * 2; },
    cxxspl::stage<"named">([](int x, auto &) { return x + 1; }),
    [](int x, auto &) { return std::to_string(x); });

  Session session;
  CHECK(pipe.run(20, session) == "41");
}

void base_context_after_keep()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"a">([](auto &) { return 5; }) | cxxspl::keep,
    [](int x, cxxspl::context<Session> & ctx) { return x + static_cast<int>(ctx.stage_index()); },
    [](int x, auto & ctx) { return x + cxxspl::kept<"a">(ctx); });

  Session session;
  CHECK(pipe.run(session) == 11);
}

void intermediates_released()
{
  int alive_in_last = -1;

  {
    auto pipe = cxxspl::pipe(
      [](auto &) { return tracked{}; },
      [](const tracked &, auto &) { return 1; },
      [&](int x, auto &) { alive_in_last = tracked::alive; return x; });

    Session session;
    CHECK(pipe.run(session) == 1);
  }

  CHECK(alive_in_last == 0);
  CHECK(tracked::alive == 0);
}

void kept_values_survive()
{
  int alive_in_last = -1;

  auto pipe = cxxspl::pipe(
    cxxspl::stage<"t">([](auto &) { return tracked{}; }) | cxxspl::keep,
    cxxspl::stop_if([](const tracked &) { return std::optional<int>{}; }),
    [](const tracked &, auto &) { return 1; },
    [&](int x, auto & ctx) { (void)cxxspl::kept<"t">(ctx); alive_in_last = tracked::alive; return x; });

  Session session;
  CHECK(pipe.run(session) == 1);
  CHECK(alive_in_last == 1);
  CHECK(tracked::alive == 0);
}

void expected_void_in_the_middle()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"check">([](int x, auto &) -> std::expected<void, std::string> {
      if (x < 0)
        return std::unexpected("negative");
      return {};
    }),
    [](auto &) { return 7; });

  Session session;
  CHECK(pipe.run(1, session) == 7);

  auto failed = pipe.run(-1, session);
  CHECK(!failed && failed.error().stage_name == "check" && failed.error().error == "negative");
}

void nested_pipe()
{
  auto inner = cxxspl::pipe<"inner">(
    cxxspl::fail_if<"positive">([](const int & x) {
      return x > 0 ? std::optional<std::string>("positive") : std::nullopt; }),
    [](int x, auto &) { return -x; });

  auto outer = cxxspl::pipe(
    [](int x, auto &) { return x - 10; },
    inner,
    [](int x, auto &) { return x * 2; });

  Session session;
  CHECK(outer.run(3, session).value() == 14);

  auto failed = outer.run(20, session);
  static_assert(std::is_same_v<decltype(failed.error().error), cxxspl::failure<std::string>>);
  CHECK(!failed && failed.error().stage_name == "inner");
  CHECK(failed.error().error.stage_name == "positive" && failed.error().error.error == "positive");
}

void validity_check()
{
  auto pipe = cxxspl::pipe(
    [](int x, auto &) { return x + 1; },
    cxxspl::stage<"s">([](int x, auto &) { return std::to_string(x); }));

  static_assert(pipe.is_valid<Session, int>());
  static_assert(!pipe.is_valid<Session, std::string>());
  static_assert(!pipe.is_valid<Session>());
  static_assert(pipe.is_valid<Session>(1));
  static_assert(pipe.check<Session, int>());
}

} // namespace

int main()
{
  validity_check();
  lvalue_stages();
  plain_callables();
  base_context_after_keep();
  intermediates_released();
  kept_values_survive();
  expected_void_in_the_middle();
  nested_pipe();

  if (failures == 0)
    std::printf("all runtime tests passed\n");
  return failures == 0 ? 0 : 1;
}
