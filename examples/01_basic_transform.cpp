
#include <cstddef>
#include <expected>
#include <iostream>
#include <string>
#include <type_traits>

#include <cxxspl/cxxspl.hpp>

struct Session
{
  int calls = 0;
};

struct Args
{
  auto operator ()(std::string input, cxxspl::context<Session> & ctx) const
  {
    ++ctx.session().calls;
    return input + " --verbose";
  }
};

struct Parse
{
  std::expected<std::size_t, std::string> operator ()(
    const std::string & args,
    auto &              ctx
  ) const
  {
    ++ctx.session().calls;
    if (args.starts_with(' '))
    {
      return std::unexpected("missing command");
    }
    return args.size();
  }
};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"args">(Args{}) | cxxspl::keep,
    cxxspl::stage<"parse">(Parse{}),
    [](std::size_t size, auto & ctx)
    {
      ++ctx.session().calls;
      std::println(std::cout, "stage {}, size: {}", ctx.stage_name(), size);
    },
    cxxspl::stage<"done">([](auto & ctx)
    {
      std::println(std::cout, "stage {}, args: {}", ctx.stage_name(), cxxspl::kept<"args">(ctx));
      return ctx.session().calls;
    })
  );

  for (auto input : {"lang build", ""})
  {
    auto session = Session{};
    auto result = pipe.run(input, session);

    static_assert(std::is_same_v<decltype(result), std::expected<int, cxxspl::failure<std::string>>>);

    if (result)
    {
      std::println(std::cout, "calls: {}", *result);
    }
    else
    {
      std::println(
        std::cout,
        "failed at stage #{} '{}' : {}",
        result.error().stage_index, result.error().stage_name, result.error().error
      );
    }
  }
}



