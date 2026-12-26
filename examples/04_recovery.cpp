// Errors are handled right after the stage that returns them. A handled error
// is not a part of the result any more
#include <expected>
#include <iostream>
#include <string>
#include <type_traits>

#include <cxxspl/cxxspl.hpp>

struct missing_file
{
  std::string path;
};

std::expected<std::string, missing_file> read_config(const std::string & path)
{
  if (path == "app.conf")
  {
    return "level=3";
  }
  if (path == "broken.conf")
  {
    return "level";
  }
  return std::unexpected(missing_file{path});
}

struct bad_level
{
  std::string text;
};

std::expected<int, bad_level> parse_level(const std::string & config)
{
  if (config.size() != 7 || !config.starts_with("level="))
  {
    return std::unexpected(bad_level{config});
  }
  return config.back() - '0';
}

int main()
{
  // on_error returns the value to go on with, map_error returns another error
  const auto pipe = cxxspl::pipe<"config">(
    cxxspl::stage<"read">(read_config),
    cxxspl::on_error(
      [](const missing_file & e)
      {
        std::cout << "no " << e.path << ", ";
        return std::string("level=1");
      }
    ),
    cxxspl::stage<"parse">(parse_level),
    cxxspl::map_error(
      [](const bad_level & e, auto & ctx)
      { return std::string(ctx.where().stage) + ": '" + e.text + "'"; }
    )
  );

  using Result = std::expected<int, std::string>;
  static_assert(std::is_same_v<decltype(pipe.run(std::string())), Result>);

  for (const std::string path : {"app.conf", "other.conf", "broken.conf"})
  {
    const Result level = pipe.run(path);
    if (level)
    {
      std::cout << "level " << *level << '\n';
    }
    else
    {
      std::cout << "error in " << level.error() << '\n';
    }
  }
}
