// A later stage reads the result of an earlier one
#include <cstddef>
#include <format>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <cxxspl/cxxspl.hpp>

int main()
{
  const auto pipe = cxxspl::pipe(
    [](const std::string & text)
      {
        std::istringstream       in(text);
        std::vector<std::string> words;
        for (std::string word; in >> word;)
        {
          words.push_back(word);
        }
        return words;
      } | cxxspl::keep_as<"words">,
    [](const std::vector<std::string> & words)
    {
      std::size_t letters = 0;
      for (const auto & word : words)
      {
        letters += word.size();
      }
      return letters;
    },
    [](std::size_t letters, auto & ctx)
    {
      const auto & words = cxxspl::kept<"words">(ctx);
      return std::format("{} letters in {} words", letters, words.size());
    }
  );
  std::print("{}\n", pipe.run(std::string("one two three")));
}
