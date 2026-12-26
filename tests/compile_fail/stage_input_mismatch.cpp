// expect: broken_at<1,.*length
#include <string>

#include <cxxspl/cxxspl.hpp>

int main()
{
  cxxspl::pipe(
    [](int x) { return x; },
    cxxspl::stage<"length">([](const std::string & s) { return s.size(); })
  ).run(1);
}
