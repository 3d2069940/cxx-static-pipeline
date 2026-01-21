
#ifndef __CXXSTP_CHECKPOINT_HPP__
#define __CXXSTP_CHECKPOINT_HPP__

#include "cxxstp/units/unit_base.hpp"

namespace cxxstp
{

namespace impl
{

template<class ...Units>
class checkpoint_impl
{

}; // class checkpoint

} // namespace impl

template<class ...Units>
using checkpoint = impl::checkpoint_impl<Units...>;

} // namespace cxxstp

#endif // __CXXSTP_CHECKPOINT_HPP__
