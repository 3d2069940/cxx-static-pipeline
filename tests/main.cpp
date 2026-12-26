#include <algorithm>
#include <expected>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include <cxxspl/cxxspl.hpp>

using cxxspl::keep_as;
using cxxspl::kept;
using cxxspl::map_error;
using cxxspl::on_error;
using cxxspl::pipe;
using cxxspl::stage;

namespace
{

int failures = 0;

void check(bool ok, std::string_view what, int line)
{
  if (!ok)
  {
    ++failures;
    std::cout << "line " << line << ": " << what << '\n';
  }
}

#define CHECK(...) check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__, __LINE__)

struct negative
{
  int value;
};

struct too_big
{
  std::string text;
};

std::expected<int, negative> not_negative(int x)
{
  if (x < 0)
  {
    return std::unexpected(negative{x});
  }
  return x;
}

std::expected<int, too_big> not_big(int x)
{
  if (x > 100)
  {
    return std::unexpected(too_big{"big"});
  }
  return x;
}

struct Session
{
  int                      base = 5;
  std::vector<std::string> log;

  void on_failure(const cxxspl::location & at, const auto &)
  {
    log.push_back(
      std::string(at.pipe) + "/" + std::string(at.stage) + "/" +
      std::to_string(at.index)
    );
  }
};

template <class Result, class Pipe>
constexpr bool returns =
  std::is_same_v<Result, decltype(std::declval<const Pipe &>().run(1))>;

// The kind of stage that lives in a .cpp file: the context type is spelled out
int add_base(int x, cxxspl::context<Session> & ctx)
{
  return x + ctx.session().base;
}

int base_instead(negative, cxxspl::context<Session> & ctx)
{
  return ctx.session().base;
}

too_big describe(negative e, cxxspl::context<Session> & ctx)
{
  return {std::to_string(e.value) + " in " + std::string(ctx.where().stage)};
}

void values()
{
  constexpr auto p =
    pipe([](int x) { return x + 1; }, [](int x) { return x * 2; });

  static_assert(returns<int, decltype(p)>);
  static_assert(p.run(1) == 4);

  constexpr auto no_input =
    pipe([] { return 20; }, [](int x) { return x + 1; });
  static_assert(no_input.run() == 21);

  int  seen   = 0;
  auto voided = pipe([&](int x) { seen = x; }, [&] { ++seen; });
  static_assert(returns<void, decltype(voided)>);
  voided.run(4);
  CHECK(seen == 5);

  // The input is neither copied nor moved on the way to the first stage
  auto       by_ref = pipe([](const std::unique_ptr<int> & v) { return *v; });
  const auto lvalue = std::make_unique<int>(3);
  CHECK(by_ref.run(lvalue) == 3);

  auto by_value = pipe(
    [](std::unique_ptr<int> v) { return v; },
    [](std::unique_ptr<int> && v) { return std::move(v); }
  );
  CHECK(*by_value.run(std::make_unique<int>(7)) == 7);

  // An expected given to run is an ordinary value
  auto from_expected =
    pipe([](const std::expected<int, negative> & v) { return v.has_value(); });
  CHECK(!from_expected.run(not_negative(-1)));
}

void sessions()
{
  Session s;

  auto p = pipe<"main", Session>(
    add_base,
    stage<"where">(
      [](int x, auto & ctx)
      {
        const auto & at = ctx.where();
        return std::string(at.pipe) + std::string(at.stage) +
               std::to_string(at.index) + ":" + std::to_string(x);
      }
    )
  );
  CHECK(p.run(1, s) == "mainwhere1:6");

  auto no_input =
    pipe<"", Session>([](auto & ctx) { return ctx.session().base; });
  CHECK(no_input.run(s) == 5);
}

void errors()
{
  auto one = pipe(not_negative, [](int x) { return x * 2; }, not_negative);
  static_assert(returns<std::expected<int, negative>, decltype(one)>);
  CHECK(one.run(2).value() == 4);
  CHECK(one.run(-2).error().value == -2);

  // The last stage is checked as well as the ones in the middle
  auto two = pipe(not_negative, not_big);
  static_assert(
    returns<std::expected<int, std::variant<negative, too_big>>, decltype(two)>
  );
  CHECK(two.run(100).value() == 100);
  CHECK(std::get<negative>(two.run(-1).error()).value == -1);
  CHECK(std::get<too_big>(two.run(200).error()).text == "big");

  int  calls = 0;
  auto stops = pipe(not_negative, [&](int x) { return ++calls, x; });
  CHECK(!stops.run(-1));
  CHECK(calls == 0);
}

void recovery()
{
  auto one = pipe(
    not_negative,
    on_error([](negative e) { return -e.value; }),
    [](int x) { return x + 1; }
  );
  static_assert(returns<int, decltype(one)>);
  CHECK(one.run(7) == 8);
  CHECK(one.run(-7) == 8);

  // A handler is only for the stage before it: other errors end the pipe, even
  // if it could accept them
  int  calls = 0;
  auto near  = pipe(
    not_negative,
    [&](int x) { return ++calls, x - 10; },
    not_negative,
    on_error([](negative) { return 0; })
  );
  static_assert(returns<std::expected<int, negative>, decltype(near)>);
  CHECK(near.run(-1).error().value == -1);
  CHECK(calls == 0);
  CHECK(near.run(1).value() == 0);

  // A stage below the handler can fail with the same error again
  auto again = pipe(
    not_negative,
    on_error([](negative e) { return e.value + 10; }),
    not_negative
  );
  static_assert(returns<std::expected<int, negative>, decltype(again)>);
  CHECK(again.run(-3).value() == 7);
  CHECK(again.run(-30).error().value == -20);

  // To handle errors of several stages, put them in a pipe. The handler gets
  // one error, not the variant
  auto group = pipe(
    pipe(not_negative, not_big),
    on_error([](const auto & e) { return static_cast<int>(sizeof(e)); })
  );
  static_assert(returns<int, decltype(group)>);
  CHECK(group.run(-1) == sizeof(negative));
  CHECK(group.run(101) == sizeof(too_big));
  CHECK(group.run(1) == 1);

  // Only the errors that are left get into the result type
  auto partly = pipe(
    pipe(not_negative, not_big),
    on_error([](negative e) { return -e.value; })
  );
  static_assert(returns<std::expected<int, too_big>, decltype(partly)>);
  CHECK(partly.run(-700).value() == 700);
  CHECK(partly.run(700).error().text == "big");

  // An error goes along the handlers until one of them accepts it, the rest are
  // skipped after that
  auto chain = pipe(
    pipe(not_negative, not_big),
    on_error([](negative) { return 1; }),
    map_error([](const too_big & e) { return e.text; }),
    on_error([](const std::string & e) { return static_cast<int>(e.size()); }),
    [](int x) { return x * 10; }
  );
  static_assert(returns<int, decltype(chain)>);
  CHECK(chain.run(-1) == 10);
  CHECK(chain.run(101) == 30);
  CHECK(chain.run(5) == 50);

  int  seen   = 0;
  auto voided = pipe(
    [](int x) -> std::expected<void, negative>
    {
      if (x < 0)
      {
        return std::unexpected(negative{x});
      }
      return {};
    },
    on_error([&](negative e) { seen = e.value; }),
    [] { return 3; }
  );
  static_assert(returns<int, decltype(voided)>);
  CHECK(voided.run(-9) == 3);
  CHECK(seen == -9);

  static_assert(
    pipe(
      [](int x) -> std::expected<int, char> { return std::unexpected(x); },
      map_error([](char c) { return c + 1; }),
      on_error([](int e) { return e * 2; })
    ).run(4) == 10
  );
}

void mapping()
{
  // Both errors become one
  auto merged = pipe(
    pipe(not_negative, not_big),
    map_error([](negative) { return too_big{"negative"}; })
  );
  static_assert(returns<std::expected<int, too_big>, decltype(merged)>);
  CHECK(merged.run(1).value() == 1);
  CHECK(merged.run(-1).error().text == "negative");
  CHECK(merged.run(101).error().text == "big");

  // A variant is a choice between errors here too
  auto split = pipe(
    not_negative,
    map_error(
      [](negative e) -> std::variant<too_big, std::string>
      {
        if (e.value < -10)
        {
          return "far";
        }
        return too_big{"near"};
      }
    ),
    on_error([](const std::string & e) { return static_cast<int>(e.size()); })
  );
  static_assert(returns<std::expected<int, too_big>, decltype(split)>);
  CHECK(split.run(-11).value() == 3);
  CHECK(split.run(-1).error().text == "near");

  // Handlers defined in a .cpp file. The context is that of the failed stage
  Session s;
  auto    p = pipe<"p", Session>(
    stage<"first">(not_negative),
    map_error(describe),
    add_base
  );
  CHECK(p.run(-1, s).error().text == "-1 in first");
  CHECK(s.log == std::vector<std::string>{"p/first/0"});

  // A handled error does not leave the pipe
  s.log.clear();
  auto handled = pipe<"", Session>(not_negative, on_error(base_instead));
  CHECK(handled.run(-1, s) == 5);
  CHECK(s.log.empty());
}

void keeping()
{
  auto p = pipe(
    [](int x) { return std::make_unique<int>(x); } | keep_as<"box">,
    [](const std::unique_ptr<int> & box) { return *box + 1; },
    stage<"double">([](int x) { return x * 2; }) | keep_as<"twice">,
    [](int) {},
    [](auto & ctx) { return *kept<"box">(ctx) + kept<"twice">(ctx); }
  );
  CHECK(p.run(10) == 32);

  auto last =
    pipe([](int x) { return std::make_unique<int>(x); } | keep_as<"box">);
  CHECK(*last.run(4) == 4);

  // The stage has no name of its own, and its name is not the name of the value
  Session s;
  auto    names = pipe<"p", Session>(
    not_negative | keep_as<"x">,
    stage<"size">(not_big) | keep_as<"y">
  );
  CHECK(!names.run(-1, s));
  CHECK(!names.run(101, s));
  CHECK(s.log == std::vector<std::string>{"p//0", "p/size/1"});

  // A nested pipe can be kept, an lvalue stage is copied
  const auto twice = pipe([](int x) { return x * 2; });
  auto       pipes = pipe(
    twice | keep_as<"a">,
    twice | keep_as<"b">,
    [](int x, auto & ctx) { return x + kept<"a">(ctx) + kept<"b">(ctx); }
  );
  CHECK(pipes.run(1) == 10);

  // kept returns what the handler put instead of the error
  auto recovered = pipe(
    not_negative | keep_as<"x">,
    on_error([](negative) { return 50; }),
    [](int x) { return x + 1; },
    [](int y, auto & ctx) { return kept<"x">(ctx) * 1000 + y; }
  );
  static_assert(returns<int, decltype(recovered)>);
  CHECK(recovered.run(-1) == 50051);
  CHECK(recovered.run(1) == 1002);

  // A handler sees the values kept before the stage that failed
  auto handler = pipe(
    not_negative,
    [](int x) { return x + 1; } | keep_as<"x">,
    not_big | keep_as<"y">,
    on_error([](const too_big &, auto & ctx) { return -kept<"x">(ctx); }),
    [](int, auto & ctx) { return kept<"x">(ctx) * 1000 + kept<"y">(ctx); }
  );
  static_assert(returns<std::expected<int, negative>, decltype(handler)>);
  CHECK(handler.run(1).value() == 2002);
  CHECK(handler.run(100).value() == 100899);
}

void nesting()
{
  Session s;

  auto inner =
    pipe<"inner", Session>(stage<"sign">(not_negative), stage<"size">(not_big));
  auto outer = pipe<"outer", Session>(
    add_base,
    inner,
    stage<"odd">(
      [](int x) -> std::expected<void, std::string>
      {
        if (x % 2 != 0)
        {
          return std::unexpected("odd");
        }
        return {};
      }
    )
  );
  using Error = std::variant<negative, too_big, std::string>;

  auto good = outer.run(1, s);
  static_assert(std::is_same_v<decltype(good), std::expected<void, Error>>);
  CHECK(good.has_value());
  CHECK(s.log.empty());

  CHECK(std::get<std::string>(outer.run(2, s).error()) == "odd");
  CHECK(s.log == std::vector<std::string>{"outer/odd/2"});

  // Every pipe the error leaves reports it
  s.log.clear();
  CHECK(std::get<too_big>(outer.run(500, s).error()).text == "big");
  CHECK(s.log == std::vector<std::string>{"inner/size/1", "outer/inner/1"});

  // A pipe without a session fits into any pipe
  auto plain = pipe([](int x) { return x * 3; });
  CHECK(pipe<"", Session>(add_base, plain).run(1, s) == 18);
  CHECK(pipe(pipe([] { return 2; }), plain).run() == 6);

  // A kept value goes into a nested pipe by reference
  auto deref  = pipe([](const std::unique_ptr<int> & box) { return *box; });
  auto by_ref = pipe(
    [](int x) { return std::make_unique<int>(x); } | keep_as<"box">,
    deref
  );
  CHECK(by_ref.run(6) == 6);

  // Errors of a nested pipe are handled outside of it one by one
  s.log.clear();
  auto handled = pipe<"outer", Session>(
    inner,
    on_error([](const too_big &, auto & ctx)
             { return static_cast<int>(ctx.where().stage.size()); })
  );
  static_assert(
    std::is_same_v<decltype(handled.run(1, s)), std::expected<int, negative>>
  );
  CHECK(handled.run(500, s).value() == 5);
  CHECK(s.log == std::vector<std::string>{"inner/size/1"});
}

struct tracked
{
  static inline int alive = 0;
  static inline int peak  = 0;

  tracked()
  {
    peak = std::max(peak, ++alive);
  }
  tracked(tracked &&)
    : tracked()
  {
  }
  ~tracked()
  {
    --alive;
  }
};

void lifetime()
{
  auto step = [](tracked &&) { return tracked{}; };
  auto p    = pipe(
    [] { return tracked{}; },
    step,
    step,
    step,
    step,
    [](tracked &&) { return tracked::alive; }
  );
  CHECK(p.run() == 1);
  CHECK(tracked::alive == 0);

  // Input, result and the temporary the result is moved from
  CHECK(tracked::peak == 3);

  auto failing = pipe(
    [] { return tracked{}; },
    [](tracked &&) -> std::expected<tracked, negative>
    { return std::unexpected(negative{}); },
    on_error([](negative) { return tracked{}; }),
    [](tracked &&) { return tracked::alive; }
  );
  CHECK(failing.run() == 1);
  CHECK(tracked::alive == 0);

  // An error may refer to the input of the failed stage: it is alive while the
  // handlers work
  auto view = pipe(
    [](int x) { return std::string(100, static_cast<char>(x)); },
    [](const std::string & text) -> std::expected<int, std::string_view>
    { return std::unexpected(std::string_view(text)); },
    map_error([](std::string_view text) { return std::string(text); })
  );
  CHECK(view.run('a').error() == std::string(100, 'a'));
}

} // namespace

int main()
{
  values();
  sessions();
  errors();
  recovery();
  mapping();
  keeping();
  nesting();
  lifetime();

  std::cout << (failures == 0 ? "ok" : "failed") << '\n';
  return failures == 0 ? 0 : 1;
}
