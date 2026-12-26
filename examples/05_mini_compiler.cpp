// A compiler-shaped program: phases are ordinary functions that could live in
// their own .cpp files, diagnostics are in the session, the front end is a pipe
// inside a pipe
#include <cctype>
#include <expected>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <cxxspl/cxxspl.hpp>

struct Session
{
  std::map<std::string, std::string> files;
  std::vector<std::string>           errors;

  void on_failure(const cxxspl::location & at, const auto &)
  {
    std::cout << "stopped in " << at.pipe << '/' << at.stage << '\n';
  }
};

using Context = cxxspl::context<Session>;

struct cannot_read
{
  std::string path;
};

// The details are already in session.errors
struct has_errors
{
};

// An error of any phase in the end becomes this one
struct exit_code
{
  int value;
};

struct Token
{
  char kind; // 'n' number, '+' plus
  int  value;
};

using Tokens = std::vector<Token>;

struct Sum
{
  std::vector<int> terms;
};

std::expected<std::string, cannot_read>
read(const std::string & path, Context & ctx)
{
  const auto & files = ctx.session().files;
  if (const auto it = files.find(path); it != files.end())
  {
    return it->second;
  }
  return std::unexpected(cannot_read{path});
}

std::expected<Tokens, has_errors> lex(const std::string & text, Context & ctx)
{
  auto & errors = ctx.session().errors;

  Tokens tokens;
  for (const char c : text)
  {
    const auto byte = static_cast<unsigned char>(c);
    if (std::isdigit(byte))
    {
      tokens.push_back({'n', c - '0'});
    }
    else if (c == '+')
    {
      tokens.push_back({'+', 0});
    }
    else if (!std::isspace(byte))
    {
      errors.push_back("unexpected character '" + std::string(1, c) + "'");
    }
  }

  // All bad characters are reported, not only the first one
  if (!errors.empty())
  {
    return std::unexpected(has_errors{});
  }
  return tokens;
}

std::expected<Sum, has_errors> parse(const Tokens & tokens, Context & ctx)
{
  Sum sum;
  for (const auto & token : tokens)
  {
    if (token.kind == 'n')
    {
      sum.terms.push_back(token.value);
    }
  }
  if (sum.terms.empty())
  {
    ctx.session().errors.push_back("empty expression");
    return std::unexpected(has_errors{});
  }
  return sum;
}

std::string emit(const Sum & sum)
{
  std::string out = "int main() { return 0";
  for (const int term : sum.terms)
  {
    out += " + " + std::to_string(term);
  }
  return out + "; }\n";
}

exit_code report_file(const cannot_read & e, Context & ctx)
{
  ctx.session().errors.push_back("cannot read " + e.path);
  return {2};
}

int main()
{
  const auto frontend = cxxspl::pipe<"frontend", Session>(
    cxxspl::stage<"lex">(lex),
    cxxspl::stage<"parse">(parse)
  );
  const auto compile = cxxspl::pipe<"compile", Session>(
    cxxspl::stage<"read">(read) | cxxspl::keep_as<"source">,
    cxxspl::map_error(report_file),
    frontend,
    cxxspl::map_error(
      [](has_errors, auto & ctx)
      {
        std::cout << "in '" << cxxspl::kept<"source">(ctx) << "':\n";
        return exit_code{1};
      }
    ),
    cxxspl::stage<"emit">(emit),
    [](std::string && code, auto & ctx)
    { return "// " + cxxspl::kept<"source">(ctx) + '\n' + std::move(code); }
  );

  for (const std::string path : {"ok.txt", "bad.txt", "missing.txt"})
  {
    Session session;
    session.files = {{"ok.txt", "1 + 2 + 3"}, {"bad.txt", "1 + x + ?"}};

    std::cout << "== " << path << '\n';

    const std::expected<std::string, exit_code> code =
      compile.run(path, session);
    if (code)
    {
      std::cout << *code;
      continue;
    }
    for (const auto & error : session.errors)
    {
      std::cout << "error: " << error << '\n';
    }
    std::cout << "exit code " << code.error().value << '\n';
  }
}
