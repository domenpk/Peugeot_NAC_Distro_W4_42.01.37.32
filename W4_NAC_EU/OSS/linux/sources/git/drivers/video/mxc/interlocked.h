#if !defined(INTERLOCKED_H)
#define INTERLOCKED_H

#include <linux/atomic.h>

static inline int32_t InterlockedCompareExchange(int32_t volatile* plDestination, int32_t lExchange, int32_t lComparand)
{
	return atomic_cmpxchg((atomic_t*)plDestination, lComparand, lExchange);
}

static inline uint32_t InterlockedAnd(uint32_t volatile* pdwDestination, uint32_t dwAnd)
{
	uint32_t dwOldValue;
	do
	{
		dwOldValue = *pdwDestination;
	} while (InterlockedCompareExchange((int32_t volatile*)pdwDestination, dwOldValue & dwAnd, dwOldValue) != dwOldValue);
	return dwOldValue;
}

static inline uint32_t InterlockedOr(uint32_t volatile* pdwDestination, uint32_t dwOr)
{
	uint32_t dwOldValue;
	do
	{
		dwOldValue = *pdwDestination;
	} while (InterlockedCompareExchange((int32_t volatile*)pdwDestination, dwOldValue | dwOr, dwOldValue) != dwOldValue);
	return dwOldValue;
}

#endif