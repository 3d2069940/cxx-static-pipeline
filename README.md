# cxxspl

Header-only C++23 library for building typed pipelines: a chain of stages where each stage receives the result of the previous one. The input of every stage, the errors that can leave the pipe and the memory for all the results are computed at compile time. A pipe returns a plain value or `std::expected`.

The intended use is compiler-like programs (read, lex, parse, emit), where all stages share one session object.

## Example

```cpp
#include <expected>
#include <string>

#include <cxxspl/cxxspl.hpp>

struct Session
{
  int limit = 100;
};

struct too_big
{
  int value;
};

std::expected<int, too_big> check(int x, cxxspl::context<Session> & ctx)
{
  if (x > ctx.session().limit)
  {
    return std::unexpected(too_big{x});
  }
  return x;
}

int main()
{
  const auto pipe = cxxspl::pipe<"demo", Session>(
    [](int x) { return x * 2; } | cxxspl::keep_as<"double">,
    check,
    [](int x, auto & ctx) { return x + cxxspl::kept<"double">(ctx); },
    [](int x) { return std::to_string(x); }
  );

  Session session;
  std::expected<std::string, too_big> result = pipe.run(10, session); // "40"
}
```

## Concepts

### Stage

A stage is any callable `f(in)` or `f(in, ctx)`; `f()` or `f(ctx)` if there is no input, that is, at the start of a pipe run without input or after a stage that returns `void`. A stage that can be called both ways is a compile error. `cxxspl::stage<"name">(f)` gives it a name, which is used in locations and in compile errors. Names are optional and may repeat; an unnamed stage is known by its index.

The result of the previous stage is passed as an rvalue, so a stage can take it by value, `T &&` or `const T &`. Results must be movable. The argument of `run` is forwarded to the first stage as is. `run` is `const`, so `mutable` lambdas do not fit; state belongs in the session.

The library does not catch exceptions: they go through `run` to the caller.

### Session

`pipe<"name", Session>(...)` runs with `run(in, session)` or `run(session)`, and every stage gets the session with `ctx.session()`. Without a session use `run(in)` or `run()`. Both template arguments of `pipe` are optional.

### Context

| Expression | Result |
| --- | --- |
| `ctx.session()` | The session |
| `ctx.where()` | `cxxspl::location{pipe, stage, index}` of the current stage; in an error handler, of the stage that failed |
| `cxxspl::kept<"name">(ctx)` | A value kept by an earlier stage |

A stage defined in a `.cpp` file takes `cxxspl::context<Session> &`, and so does an error handler. `kept` needs the exact context type, so functions that use it take `auto &`.

### Keep

`f | cxxspl::keep_as<"name">` keeps the result of a stage, and later stages read it with `kept<"name">(ctx)`. The left side is a callable, a `stage<"name">(f)` or a nested pipe. The next stage gets the result as `const T &`. The value lives until `run` returns.

The two names are independent: the name of a stage says who (in locations and messages), the name in `keep_as` says what. The latter is required and unique inside a pipe. It is a compile error to read a value that no stage keeps, or one that does not exist yet. Values of an outer pipe are not visible in a nested one.

Other results are destroyed after the stage that consumes them. If a result refers to its input (tokens with `std::string_view` into the source text), keep the input.

### Errors

A stage that can fail returns `std::expected<T, E>`; the next stage gets `T`. An error ends the pipe at once, unless there is a handler right after the stage:

| Handler | `f` | After it |
| --- | --- | --- |
| `cxxspl::on_error(f)` | `f(error)` or `f(error, ctx)` returns a value | The pipe goes on with this value instead of the result of the stage |
| `cxxspl::map_error(f)` | `f(error)` or `f(error, ctx)` returns another error | The next handler gets the new error; if there is none, it ends the pipe |

```cpp
cxxspl::pipe(
  read_config,
  cxxspl::on_error([](const missing_file &) { return default_text(); }),
  parse_config,
  cxxspl::map_error([](const bad_syntax & e, auto & ctx) { return report(e, ctx.where()); })
);
```

There may be several handlers in a row. The error goes along them until `on_error` accepts it; the rest are skipped then. `f` is called with one error, not with a `std::variant` of them; an error it cannot be called with goes on to the next handler. An error that no handler has accepted ends the pipe.

A handler that accepts none of the errors is a compile error, and so is `on_error` whose value does not convert to the result of the stage.

To handle the errors of several stages in one place, put them in a nested pipe:

```cpp
cxxspl::pipe(
  cxxspl::pipe(lex, parse),
  cxxspl::map_error(to_exit_code),
  emit
);
```

The type `run` returns depends on the errors nobody handled:

| Errors left | `run` returns |
| --- | --- |
| none | `T` |
| `E` | `std::expected<T, E>` |
| `E1`, `E2`, ... | `std::expected<T, std::variant<E1, E2, ...>>` |

Equal types are listed once. If the error is itself a `std::variant`, its alternatives are listed separately.

If the session has `on_failure(const cxxspl::location &, const auto & error)`, it is called for an error that leaves a pipe, with the stage that returned it. For nested pipes it is called for each of them, from the inside out, even if the outer pipe handles the error afterwards. A member with a different signature is ignored.

A handler sees the values kept before the stage that failed. If that stage has `keep_as`, the value `on_error` returns is kept under its name. The input of the stage is alive while its handlers work, so an error may refer to it; an error that leaves the pipe must not.

### Nested pipes

A pipe is a stage of another pipe if it has the same session type or none. The name of the pipe is the name of the stage. Its errors are added to the errors of the outer pipe.

### Compile errors

Stages are checked in `run`, since the input type is not known earlier. The message contains a type that says which stage is wrong:

| Type | Meaning |
| --- | --- |
| `broken_at<Index, Name, Input, Fn>` | The stage cannot be called with this input |
| `not_const_at<Index, Name, Fn>` | The stage can be called only as non-`const`: its `operator()` is not `const`, or it is a `mutable` lambda |
| `ambiguous_at<Index, Name, Fn>` | The stage can be called both with and without `ctx` |
| `void_keep_at<Index, Name>` | `keep_as` is applied to a stage that returns nothing |
| `unused_handler_at<Index, Name, Errors, Fn>` | The handler accepts none of `Errors`, those of the stage before it that are not handled yet |
| `bad_handler_at<Index, Name, Returned, Value>` | `on_error` returns `Returned`, which does not convert to `Value`, or `map_error` returns `void` |

An error in the body of a generic lambda is reported by the compiler first; the message of the library may follow.

## How it works

`run` turns the stages into a list of flows, one per stage. A flow is only a type, chosen by the kind of the stage and by what is known at that point: the current value, the kept values and the errors of the last stage.

| Flow | What it does |
| --- | --- |
| `call_flow` | Calls the stage. If it fails, gives the error to the handlers after it; if the error is left, the pipe ends |
| `handler_flow` | Only checks the handler and computes the errors that are left after it |

The results are in a `frame` on the stack; the library itself does not allocate. Kept values have their own places. The others alternate between two buffers, input and output of the current stage, so the space for them does not grow with the number of stages.

## Layout

| Path | Purpose |
| --- | --- |
| `include/cxxspl/cxxspl.hpp` | Umbrella header |
| `include/cxxspl/pipe.hpp` | `pipe`: checks and the run itself |
| `include/cxxspl/stage.hpp` | `stage`, `keep_as`, `on_error`, `map_error` |
| `include/cxxspl/context.hpp` | `context`, `location`, `kept` |
| `include/cxxspl/detail/flow.hpp` | Flows and choosing them |
| `include/cxxspl/detail/state.hpp` | What is known at compile time between two stages |
| `include/cxxspl/detail/problem.hpp` | Types for compile errors |
| `include/cxxspl/detail/frame.hpp` | Memory of one run |
| `include/cxxspl/detail/result.hpp` | Value and errors of a stage and of a pipe |
| `include/cxxspl/detail/common.hpp` | Calling a stage, a stand-in for `void` |
| `include/cxxspl/detail/type_list.hpp` | Joining type lists |
| `include/cxxspl/detail/fixed_string.hpp` | Compile-time string used for names |
| `examples/` | From basic transforms to a mini compiler |
| `tests/main.cpp` | Runtime tests |
| `tests/compile_fail/` | Programs that must fail to compile; each has a `// expect: <regex>` line |

## Building

Requirements: CMake 3.21+ and a C++23 compiler with `std::expected`. Tested with clang and gcc.

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Options (default `ON` only when this is the top-level project):

- `BUILD_TESTS`: build the tests and register the compile-fail checks with ctest
- `BUILD_EXAMPLES`: build the examples
- `CXXSPL_INSTALL`: generate install rules

## Using in a project

As a subdirectory:

```cmake
add_subdirectory(cxxspl)
target_link_libraries(app PRIVATE cxxspl::cxxspl)
```

Or after `cmake --install build --prefix <dir>`:

```cmake
find_package(cxxspl CONFIG REQUIRED)
target_link_libraries(app PRIVATE cxxspl::cxxspl)
```

## Status

Early stage

## License

MIT, see [LICENSE](LICENSE).
