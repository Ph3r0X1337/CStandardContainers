#include "TestAllocator.h"

typedef struct S_CSC_TestAllocatorVirtualTable
{
    CSC_IBaseInterfaceVirtualTable baseInterfaceVTable;
    CSC_IAllocatorVirtualTable allocatorInterfaceVTable;
} CSC_TestAllocatorVirtualTable;

static CSC_PCVOID CSCMETHOD CSC_TestAllocatorIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType);

static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorInit(_Inout_ CSC_IAllocator* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorCleanup(_Inout_ CSC_IAllocator* CONST pThis);
static CSC_PVOID CSCMETHOD CSC_TestAllocatorIAllocatorAlloc(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size);
static CSC_PVOID CSCMETHOD CSC_TestAllocatorIAllocatorAllocZero(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size);
static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorFree(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_PVOID pMemoryBlock, _In_ CONST CSC_SIZE_T size);
static CSC_BOOLEAN CSCMETHOD CSC_TestAllocatorIAllocatorIsUsable(_Inout_ CONST CSC_IAllocator* CONST pThis);

static CONST CSC_TestAllocatorVirtualTable g_testAllocatorVirtualTable =
{
    {
        CSC_TestAllocatorIBaseInterfaceGetInterface
    },
    {
        CSC_TestAllocatorIAllocatorInit,
        CSC_TestAllocatorIAllocatorCleanup,
        CSC_TestAllocatorIAllocatorAlloc,
        CSC_TestAllocatorIAllocatorAllocZero,
        CSC_TestAllocatorIAllocatorFree,
        CSC_TestAllocatorIAllocatorIsUsable
    }
};


static CSC_STATUS CSCMETHOD CSC_TestAllocatorZeroMemory(_Out_ CSC_TestAllocator* CONST pThis)
{
    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pThis->baseInterface.pIBaseInterfaceVirtualTable = (CONST CSC_IBaseInterfaceVirtualTable*)NULL;
    pThis->allocatorInterface.pIAllocatorVirtualTable = (CONST CSC_IAllocatorVirtualTable*)NULL;

    pThis->countdownData.usableCountdown = (CSC_SIZE_T)0;
    pThis->countdownData.allocationCountdown = (CSC_SIZE_T)0;

    pThis->statistics.relativeAllocationCount = (CSC_INT)0;
    pThis->statistics.absoluteAllocationCount = (CSC_UINT)0;
    pThis->statistics.regularAllocationCount = (CSC_UINT)0;
    pThis->statistics.zeroAllocationCount = (CSC_UINT)0;
    pThis->statistics.releaseCount = (CSC_UINT)0;

    pThis->initialized = (CSC_BOOLEAN)FALSE;

    pThis->pIAllocator = (CONST CSC_IAllocator*)NULL;

    return CSC_STATUS_SUCCESS;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorInitialize(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status == CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_TestAllocatorZeroMemory(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!CSC_IAllocatorIsUsable(pIAllocator))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pThis->baseInterface.pIBaseInterfaceVirtualTable = &g_testAllocatorVirtualTable.baseInterfaceVTable;
    pThis->allocatorInterface.pIAllocatorVirtualTable = &g_testAllocatorVirtualTable.allocatorInterfaceVTable;

    pThis->countdownData.usableCountdown = CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE;
    pThis->countdownData.allocationCountdown = CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE;

    pThis->initialized = (CSC_BOOLEAN)TRUE;

    pThis->pIAllocator = pIAllocator;

    return CSC_STATUS_SUCCESS;
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorDestroy(_Inout_ CSC_TestAllocator* CONST pThis)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        return CSC_TestAllocatorZeroMemory(pThis);
    }
}


CSC_PVOID CSCMETHOD CSC_TestAllocatorAlloc(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    return (CSC_PVOID)NULL;
}

CSC_PVOID CSCMETHOD CSC_TestAllocatorAllocZero(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    return (CSC_PVOID)NULL;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorFree(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_PVOID pMemoryBlock, _In_ CONST CSC_SIZE_T size)
{
    return CSC_STATUS_INVALID_PARAMETER;
}


CSC_BOOLEAN CSCMETHOD CSC_TestAllocatorIsUsable(_Inout_ CSC_TestAllocator* CONST pThis)
{
    return (CSC_BOOLEAN)FALSE;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorSetUsableCountdown(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T usableCountdown)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorSetAllocationCountdown(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T allocationCountdown)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorSetCountdowns(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T usableCountdown, _In_ CONST CSC_SIZE_T allocationCountdown)
{
    return CSC_STATUS_INVALID_PARAMETER;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorResetUsableCountdown(_Inout_ CSC_TestAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorResetAllocationCountdown(_Inout_ CSC_TestAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorResetCountdowns(_Inout_ CSC_TestAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorResetStatistics(_Inout_ CSC_TestAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorIsValid(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorQueryCountdowns(_In_ CONST CSC_TestAllocator* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorCountdownData* CONST pCountdowns)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorQueryStatistics(_In_ CONST CSC_TestAllocator* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorStatistics* CONST pStatistics)
{
    return CSC_STATUS_INVALID_PARAMETER;
}


CSC_IBaseInterface* CSCMETHOD CSC_TestAllocatorGetIBaseInterface(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return (CSC_IBaseInterface*)NULL;
}

CSC_IAllocator* CSCMETHOD CSC_TestAllocatorGetIAllocator(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return (CSC_IAllocator*)NULL;
}

CSC_IAllocator* CSCMETHOD CSC_TestAllocatorGetInnerAllocator(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return (CSC_IAllocator*)NULL;
}


static CSC_PCVOID CSCMETHOD CSC_TestAllocatorIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType)
{
    CONST CSC_TestAllocator* CONST pTestAllocator = (CONST CSC_TestAllocator* CONST)pThis;

    if (CSC_TestAllocatorIsValid(pTestAllocator) != CSC_STATUS_SUCCESS)
    {
        return (CSC_PCVOID)NULL;
    }

    switch (interfaceType)
    {
        case csc_bit_IAllocator:
        {
            return (CSC_PCVOID)&pTestAllocator->allocatorInterface;
        }

        default:
        {
            return (CSC_PCVOID)NULL;
        }
    }

    return (CSC_PCVOID)NULL;
}


static CSC_TestAllocator* CSCMETHOD CSC_TestAllocatorIAllocatorGetObjectPointer(_In_ CONST CSC_IAllocator* CONST pThis)
{
    if (!pThis || pThis->pIAllocatorVirtualTable != &g_testAllocatorVirtualTable.allocatorInterfaceVTable)
    {
        return (CSC_TestAllocator*)NULL;
    }
    else
    {
        return (CSC_TestAllocator*)((CONST CSC_BYTE* CONST)pThis - CSC_OFFSETOF(CSC_TestAllocator, allocatorInterface));
    }
}

static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorInit(_Inout_ CSC_IAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorCleanup(_Inout_ CSC_IAllocator* CONST pThis)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

static CSC_PVOID CSCMETHOD CSC_TestAllocatorIAllocatorAlloc(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    return (CSC_PVOID)NULL;
}

static CSC_PVOID CSCMETHOD CSC_TestAllocatorIAllocatorAllocZero(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    return (CSC_PVOID)NULL;
}

static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorFree(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_PVOID pMemoryBlock, _In_ CONST CSC_SIZE_T size)
{
    return CSC_STATUS_INVALID_PARAMETER;
}

static CSC_BOOLEAN CSCMETHOD CSC_TestAllocatorIAllocatorIsUsable(_Inout_ CONST CSC_IAllocator* CONST pThis)
{
    return (CSC_BOOLEAN)FALSE;
}