// expect: stage cannot be called with the result of the previous one
#include <string>

#include <cxxspl/cxxspl.hpp>

int main()
{
  auto inner = cxxspl::pipe([](const std::string & s) { return s.size(); });
  cxxspl::pipe([](int x) { return x; }, inner).run(1);
}
