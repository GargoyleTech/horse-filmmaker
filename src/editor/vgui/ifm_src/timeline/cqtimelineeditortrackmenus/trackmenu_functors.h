// Local stand-ins (copies of the accepted templates/functor_update_*_r7.cpp bodies) so that the addresses of the
// locals passed as const & arguments do not escape (see utl_dtor_fix/NOTES.md): lets cl pack their stack slots.
#pragma once
#define private public
#define protected public
#include "tier1/functors.h"
#undef private
#undef protected
// DECOMP: soft

template < typename FUNC, typename ARG >
__declspec( noinline ) void SoftUpdateFunctor_85680( CFunctor **ppFunctor, FUNC pfn, const ARG &arg )
{
	typedef CFunctor1< FUNC, ARG > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_pfnProxied = pfn;
			pFunctor->m_arg1 = arg;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pfn, arg );
}

template < typename FUNC, typename ARG1, typename ARG2 >
__declspec( noinline ) void SoftUpdateFunctor2_16cdf0( CFunctor **ppFunctor, FUNC pfn, const ARG1 &arg1, const ARG2 &arg2 )
{
	typedef CFunctor2< FUNC, ARG1, ARG2 > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_pfnProxied = pfn;
			pFunctor->m_arg1 = arg1;
			pFunctor->m_arg2 = arg2;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pfn, arg1, arg2 );
}

template < typename FUNC, typename ARG1, typename ARG2, typename ARG3 >
__declspec( noinline ) void SoftUpdateFunctor3_16d1d0( CFunctor **ppFunctor, FUNC pfn, const ARG1 &arg1, const ARG2 &arg2, const ARG3 &arg3 )
{
	typedef CFunctor3< FUNC, ARG1, ARG2, ARG3 > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_pfnProxied = pfn;
			pFunctor->m_arg1 = arg1;
			pFunctor->m_arg2 = arg2;
			pFunctor->m_arg3 = arg3;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pfn, arg1, arg2, arg3 );
}

template < typename FUNC, typename ARG1, typename ARG2, typename ARG3, typename ARG4 >
__declspec( noinline ) void SoftUpdateFunctor4_16cd40( CFunctor **ppFunctor, FUNC pfn, const ARG1 &arg1, const ARG2 &arg2, const ARG3 &arg3, const ARG4 &arg4 )
{
	typedef CFunctor4< FUNC, ARG1, ARG2, ARG3, ARG4 > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_pfnProxied = pfn;
			pFunctor->m_arg1 = arg1;
			pFunctor->m_arg2 = arg2;
			pFunctor->m_arg3 = arg3;
			pFunctor->m_arg4 = arg4;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pfn, arg1, arg2, arg3, arg4 );
}
template < class OBJ, typename FUNC >
__declspec( noinline ) void SoftUpdateMemberFunctor0_16eba0( CFunctor **ppFunctor, OBJ *pObject, FUNC pfn )
{
	typedef CMemberFunctor0< OBJ *, FUNC > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_Proxy.Set( pObject, pfn );
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pObject, pfn );
}

template < class OBJ, typename FUNC, typename ARG >
__declspec( noinline ) void SoftUpdateMemberFunctor_85700( CFunctor **ppFunctor, OBJ *pObject, FUNC pfn, const ARG &arg )
{
	typedef CMemberFunctor1< OBJ *, FUNC, ARG > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_Proxy.Set( pObject, pfn );
			pFunctor->m_arg1 = arg;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pObject, pfn, arg );
}

template < class OBJ, typename FUNC, typename ARG1, typename ARG2 >
__declspec( noinline ) void SoftUpdateMemberFunctor2_16ec30( CFunctor **ppFunctor, OBJ *pObject, FUNC pfn, const ARG1 &arg1, const ARG2 &arg2 )
{
	typedef CMemberFunctor2< OBJ *, FUNC, ARG1, ARG2 > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_Proxy.Set( pObject, pfn );
			pFunctor->m_arg1 = arg1;
			pFunctor->m_arg2 = arg2;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pObject, pfn, arg1, arg2 );
}

template < class OBJ, typename FUNC, typename ARG1, typename ARG2, typename ARG3, typename ARG4 >
__declspec( noinline ) void SoftUpdateMemberFunctor4_16ece0( CFunctor **ppFunctor, OBJ *pObject, FUNC pfn, const ARG1 &arg1, const ARG2 &arg2, const ARG3 &arg3, const ARG4 &arg4 )
{
	typedef CMemberFunctor4< OBJ *, FUNC, ARG1, ARG2, ARG3, ARG4 > Functor_t;
	if ( *ppFunctor )
	{
		Functor_t *pFunctor = dynamic_cast< Functor_t * >( *ppFunctor );
		if ( pFunctor )
		{
			pFunctor->m_Proxy.Set( pObject, pfn );
			pFunctor->m_arg1 = arg1;
			pFunctor->m_arg2 = arg2;
			pFunctor->m_arg3 = arg3;
			pFunctor->m_arg4 = arg4;
			return;
		}
		(*ppFunctor)->Release();
	}
	*ppFunctor = new Functor_t( pObject, pfn, arg1, arg2, arg3, arg4 );
}
// DECOMP: endsoft
