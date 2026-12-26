// expect: stage must be callable as const
#include <cxxspl/cxxspl.hpp>

struct counter
{
  int operator()(int x)
  {
    return x + ++m_calls;
  }

  int m_calls = 0;
};

int main()
{
  cxxspl::pipe(counter{}).run(1);
}
