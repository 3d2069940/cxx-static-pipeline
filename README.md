# cxxspl

Header-only C++23 library for building typed pipelines: a chain of stages where each stage receives the result of the previous one and a context. Input and output types, possible errors and kept results are computed at compile time, and a pipe returns either a plain value or `std::expected<Value, failure<Error>>`.

The intended use is compiler-like programs (read, lex, parse, emit), where all stages share one session object and a failure must say which stage produced it.

## Example

```cpp
#include <string>
#include <cxxspl/cxxspl.hpp>

struct Session {};

int main()
{
  auto pipe = cxxspl::pipe<"demo">(
    cxxspl::stage<"double">([](int x, auto &) { return x * 2; }) | cxxspl::keep,
    [](int x, auto & ctx) { return x + cxxspl::kept<"double">(ctx); },
    [](int x, auto &) { return std::to_string(x); }
  );

  Session session;
  std::string result = pipe.run(10, session); // "40"
}
```

A stage is any callable `f(input, ctx)` (or `f(ctx)` for the first stage of a pipe without input). The context is always the last argument.

## Concepts

- **stage**: `cxxspl::stage<"name">(callable)`. A plain callable passed to `pipe` becomes an unnamed stage. Names must be unique inside a pipe (empty names are allowed repeatedly).
- **keep**: `stage<"name">(f) | cxxspl::keep` stores the result so that later stages can read it with `cxxspl::kept<"name">(ctx)`. Kept values live in the frame of the running pipe.
- **context**: `ctx.session()` gives access to the shared session; `pipe_name()`, `stage_name()`, `stage_index()` describe the current stage. Take the context as `auto &` to see kept results; `context<Session> &` hides them.
- **errors**: a stage may return `std::expected<T, E>` or `std::optional<T>` (empty means `no_value`). The pipe stops at the first failure and returns `failure<E>` with the stage index, name and error. Several error types become a `std::variant`. A pipe without fallible stages returns the value directly.
- **flow stages**:
  - `stop_if(pred)` finishes the pipe early when the predicate returns `true` or a value;
  - `fail_if(pred)` fails the pipe when the predicate returns an `std::optional<E>` with a value;
  - `branch(pred, then_stage, else_stage)` runs one of two stages that return the same type.
- **nested pipes**: a pipe can be used as a stage of another pipe; its failure becomes `failure<failure<E>>`.
- **type checks**: `Pipe::is_valid<Session, In...>()` returns whether the pipe accepts the input; `Pipe::check<Session, In...>()` fails to compile with the stage diagnostic if it does not.

## Layout

| Path | Purpose |
| --- | --- |
| `include/cxxspl/cxxspl.hpp` | Umbrella header |
| `include/cxxspl/stage.hpp` | `stage`, `keep` |
| `include/cxxspl/pipe.hpp` | `pipe`, compile-time walk over stages, running the chain |
| `include/cxxspl/flow.hpp` | `stop_if`, `fail_if`, `branch` |
| `include/cxxspl/context.hpp` | `context`, `kept` |
| `include/cxxspl/result.hpp` | Result and error type computation (`failure`, `no_value`) |
| `include/cxxspl/detail/fixed_string.hpp` | Compile-time string used for names |
| `include/cxxspl/layer.hpp`, `session.hpp` | Placeholders, not implemented yet |
| `examples/` | Usage examples, from basic transforms to a mini compiler |
| `tests/main.cpp` | Runtime tests |
| `tests/compile_fail/` | Programs that must fail to compile; each has a `// expect: <regex>` line |

## Building

Requirements: CMake 3.21+ and a C++23 compiler (`std::expected`, `std::unreachable`). The project is developed with clang.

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
