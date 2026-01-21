
#ifndef __CXXSTP_GUARD_HPP__
#define __CXXSTP_GUARD_HPP__

#include "cxxstp/units/unit_base.hpp"

namespace cxxstp
{

namespace impl
{

template<class Pred, class Then, class Else>
class guard_impl
{

}; // class guard_impl

} // namespace cxxstp

template<class Pred, class Then, class Else>
using guard = impl::guard_impl<Pred, Then, Else>;

} // namespace cxxstp

#endif // __CXXSTP_GUARD_HPP__
