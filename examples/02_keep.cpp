// keep / kept: a later stage reads the result of an earlier one without threading it through
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <cxxspl/cxxspl.hpp>

struct Session {};

using Tokens = std::vector<std::string>;

struct Summary
{
  std::size_t tokens;
  std::size_t longest;
};

int main()
{
  auto pipe = cxxspl::pipe(
    cxxspl::stage<"lex">([](const std::string & text, auto &)
    {
      Tokens tokens;
      std::istringstream in{text};

      for (std::string word; in >> word;)
      {
        tokens.emplace_back(std::move(word));
      }
      return tokens;
    }) | cxxspl::keep,

    cxxspl::stage<"measure">([](const Tokens & tokens, auto &)
    {
      std::size_t longest = 0;
      
      for (const auto & token : tokens)
      {
        longest = std::max(longest, token.size());
      }
      return longest;
    }),
    // The input is the output of "measure"; the tokens come from the context
    cxxspl::stage<"summary">([](std::size_t longest, auto & ctx)
    {
      return Summary{cxxspl::kept<"lex">(ctx).size(), longest};
    })
  );

  auto session = Session{};
  const Summary summary = pipe.run(std::string{"let answer = forty two"}, session);
  std::println(std::cout, "tokens: {}, longest: {}", summary.tokens, summary.longest);
}
