// A compiler-shaped pipe: services live in the session, phases stop when diagnostics were reported
#include <cctype>
#include <cstddef>
#include <expected>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <cxxspl/cxxspl.hpp>

struct Diagnostics
{
  std::vector<std::string> errors;

  void error(std::string message) { errors.push_back(std::move(message)); }
  bool failed() const { return !errors.empty(); }
};

struct Session
{
  std::map<std::string, std::string> files;
  Diagnostics diags;
};

struct io_error
{
  std::string path;
};

struct Token
{
  char kind; // 'n' number, '+' plus
  int value;
};

using Tokens = std::vector<Token>;

struct Sum
{
  std::vector<int> terms;
};

int main()
{
  auto compile = cxxspl::pipe<"compile">(
    cxxspl::stage<"read">([](const std::string & path, auto & ctx) -> std::expected<std::string, io_error> {
      const auto & files = ctx.session().files;
      if (const auto it = files.find(path); it != files.end())
        return it->second;
      return std::unexpected(io_error{path});
    }),

    cxxspl::stage<"lex">([](const std::string & text, auto & ctx) {
      Tokens tokens;
      for (std::size_t i = 0; i < text.size(); ++i)
      {
        const char c = text[i];
        if (std::isspace(static_cast<unsigned char>(c)))
          continue;
        if (c == '+')
          tokens.push_back({'+', 0});
        else if (std::isdigit(static_cast<unsigned char>(c)))
          tokens.push_back({'n', c - '0'});
        else
          ctx.session().diags.error("unexpected character '" + std::string(1, c) + "'");
      }
      return tokens;
    }) | cxxspl::keep,

    // Lexing reports all errors, then the pipe stops before parsing
    cxxspl::stop_if<"lex-errors">([](const Tokens &, auto & ctx) -> std::optional<std::string> {
      if (ctx.session().diags.failed())
        return std::string{};
      return std::nullopt;
    }),

    cxxspl::stage<"parse">([](const Tokens & tokens, auto & ctx) {
      Sum sum;
      for (const auto & token : tokens)
        if (token.kind == 'n')
          sum.terms.push_back(token.value);
      if (sum.terms.empty())
        ctx.session().diags.error("empty expression");
      return sum;
    }),

    cxxspl::stage<"emit">([](const Sum & sum, auto & ctx) {
      std::string out = "// " + std::to_string(cxxspl::kept<"lex">(ctx).size()) + " tokens\nint main() { return 0";
      for (int term : sum.terms)
        out += " + " + std::to_string(term);
      return out + "; }\n";
    })
  );

  auto session = Session{};
  session.files = {
    {"ok.txt", "1 + 2 + 3"},
    {"bad.txt", "1 + x + ?"},
  };

  for (const std::string path : {"ok.txt", "bad.txt", "missing.txt"})
  {
    session.diags = {};
    const auto result = compile.run(path, session);

    std::cout << "== " << path << '\n';
    if (!result)
      std::cout << "cannot read " << result.error().error.path << '\n';
    else if (session.diags.failed())
      for (const auto & error : session.diags.errors)
        std::cout << "error: " << error << '\n';
    else
      std::cout << *result;
  }
}
