
#ifndef __CXXSTP_SUBPIPE_HPP__
#define __CXXSTP_SUBPIPE_HPP__

namespace cxxstp
{

namespace impl
{

template<class ...Units>
class subpipe_impl
{

}; // class subpipe_impl

} // namespace impl

template<class ...Units>
using subpipe = impl::subpipe_impl<Units...>;

} // namespace cxxstp

#endif // __CXXSTP_SUBPIPE_HPP__
