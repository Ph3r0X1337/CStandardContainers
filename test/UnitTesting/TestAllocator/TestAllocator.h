#ifndef CSC_STANDARD_ALLOCATOR
#define CSC_STANDARD_ALLOCATOR

#ifdef __cplusplus
extern "C"
{
#endif

#include <CStandardContainers.h>

#define CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE (CSC_SIZE_T)-1

typedef struct S_CSC_TestAllocatorCountdownData
{
    CSC_SIZE_T usableCountdown;         /* Amount of IAllocatorIsUsable calls before the method starts failing. */
    CSC_SIZE_T allocationCountdown;     /* Amount of IAllocatorAlloc* calls before the method starts failing. */
} CSC_TestAllocatorCountdownData;

typedef struct S_CSC_TestAllocatorStatistics
{
    CSC_INT relativeAllocationCount;                    /* Count of active allocation buffers, calling IAllocatorAlloc* increments the count, while the use of IAllocatorFree decrements it. */
    CSC_UINT absoluteAllocationCount;                   /* Count of invocations of the IAllocatorAlloc* calls that were made. */
    CSC_UINT regularAllocationCount;                    /* Count of invocations of the regular allocation (IAllocatorAlloc) calls that were made. */
    CSC_UINT zeroAllocationCount;                       /* Count of invocations of the zero allocation (IAllocatorAllocZero) calls that were made. */
    CSC_UINT releaseCount;                              /* Count of invocations of the free (IAllocatorFree) calls that were made. */
    CSC_UINT usableCount;                               /* Count of invocations of the usable (IAllocatorIsUsable) calls that were made. */
    CSC_UINT regularAllocationFailureCount;             /* Count of failed invocations of the regular allocation (IAllocatorAlloc) calls that were made and were not impacted by the countdown. */
    CSC_UINT zeroAllocationFailureCount;                /* Count of failed invocations of the zero allocation (IAllocatorAllocZero) calls that were made and were not impacted by the countdown. */
    CSC_UINT releaseFailureCount;                       /* Count of failed invocations of the free (IAllocatorFree) calls that were made. */
    CSC_UINT usableFailureCount;                        /* Count of failed invocations of the usable (IAllocatorIsUsable) calls that were made and were not impacted by the countdown. */
    CSC_UINT simulatedRegularAllocationFailureCount;    /* Count of failed invocations of the regular allocation (IAllocatorAlloc) calls that were made and were simulated due to the countdown having reached zero. */
    CSC_UINT simulatedZeroAllocationFailureCount;       /* Count of failed invocations of the zero allocation (IAllocatorAllocZero) calls that were made and were simulated due to the countdown having reached zero. */
    CSC_UINT simulatedUsableFailureCount;               /* Count of failed invocations of the usable (IAllocatorIsUsable) calls that were made and were simulated due to the countdown having reached zero. */
} CSC_TestAllocatorStatistics;

typedef struct S_CSC_TestAllocator
{
    CSC_IBaseInterface baseInterface;
    CSC_IAllocator allocatorInterface;
    CSC_TestAllocatorCountdownData countdownData;
    CSC_TestAllocatorStatistics statistics;
    CONST CSC_IAllocator* pIAllocator;
    CSC_BOOLEAN initialized;
} CSC_TestAllocator;

CSC_STATUS CSCMETHOD CSC_TestAllocatorInitialize(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator);
CSC_STATUS CSCMETHOD CSC_TestAllocatorDestroy(_Inout_ CSC_TestAllocator* CONST pThis);

CSC_PVOID CSCMETHOD CSC_TestAllocatorAlloc(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size);
CSC_PVOID CSCMETHOD CSC_TestAllocatorAllocZero(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size);

CSC_STATUS CSCMETHOD CSC_TestAllocatorFree(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_PVOID pMemoryBlock, _In_ CONST CSC_SIZE_T size);

CSC_BOOLEAN CSCMETHOD CSC_TestAllocatorIsUsable(_Inout_ CSC_TestAllocator* CONST pThis);

CSC_STATUS CSCMETHOD CSC_TestAllocatorSetUsableCountdown(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T usableCountdown);
CSC_STATUS CSCMETHOD CSC_TestAllocatorSetAllocationCountdown(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T allocationCountdown);
CSC_STATUS CSCMETHOD CSC_TestAllocatorSetCountdowns(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T usableCountdown, _In_ CONST CSC_SIZE_T allocationCountdown);

CSC_STATUS CSCMETHOD CSC_TestAllocatorResetUsableCountdown(_Inout_ CSC_TestAllocator* CONST pThis);
CSC_STATUS CSCMETHOD CSC_TestAllocatorResetAllocationCountdown(_Inout_ CSC_TestAllocator* CONST pThis);
CSC_STATUS CSCMETHOD CSC_TestAllocatorResetCountdowns(_Inout_ CSC_TestAllocator* CONST pThis);

CSC_STATUS CSCMETHOD CSC_TestAllocatorResetStatistics(_Inout_ CSC_TestAllocator* CONST pThis);

CSC_STATUS CSCMETHOD CSC_TestAllocatorIsValid(_In_ CONST CSC_TestAllocator* CONST pThis);

CSC_STATUS CSCMETHOD CSC_TestAllocatorQueryCountdowns(_In_ CONST CSC_TestAllocator* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorCountdownData* CONST pCountdowns);
CSC_STATUS CSCMETHOD CSC_TestAllocatorQueryStatistics(_In_ CONST CSC_TestAllocator* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorStatistics* CONST pStatistics);

CSC_IBaseInterface* CSCMETHOD CSC_TestAllocatorGetIBaseInterface(_In_ CONST CSC_TestAllocator* CONST pThis);
CSC_IAllocator* CSCMETHOD CSC_TestAllocatorGetIAllocator(_In_ CONST CSC_TestAllocator* CONST pThis);
CSC_IAllocator* CSCMETHOD CSC_TestAllocatorGetInnerAllocator(_In_ CONST CSC_TestAllocator* CONST pThis);

#ifdef __cplusplus
}
#endif

#endif