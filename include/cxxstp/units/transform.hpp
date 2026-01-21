
#ifndef __CXXSTP_TRANSFORM_HPP__
#define __CXXSTP_TRANSFORM_HPP__

#include "cxxstp/units/unit_base.hpp"

namespace cxxstp
{

namespace impl
{

template<class In, class Out>
class transform_impl : public unit_base<In, Out>
{

}; // class transform_impl

} // namespace impl

template<class In, class Out>
using transform = impl::transform_impl<In, Out>;

} // namespace cxxstp

#endif // __CXXSTP_TRANSFORM_HPP__
