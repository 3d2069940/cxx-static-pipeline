
#ifndef __CXXSTP_BRANCH_HPP__
#define __CXXSTP_BRANCH_HPP__


#include "cxxstp/units/unit_base.hpp"

namespace cxxstp
{

namespace impl
{

template<class ...Cases>
class branch_impl
{

}; // class branch

} // namespace impl

template<class ...Cases>
using branch = impl::branch_impl<Cases...>;

} // namespace cxxstp

#endif // __CXXSTP_BRANCH_HPP__
