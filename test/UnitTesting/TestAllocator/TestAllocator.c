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


static CSC_STATUS CSCAPI CSC_TestAllocatorResetStatisticsImpl(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorStatistics* CONST pStatistics)
{
    if (!pStatistics)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pStatistics->relativeAllocationCount = (CSC_INT)0;
    pStatistics->absoluteAllocationCount = (CSC_UINT)0;
    pStatistics->regularAllocationCount = (CSC_UINT)0;
    pStatistics->zeroAllocationCount = (CSC_UINT)0;
    pStatistics->releaseCount = (CSC_UINT)0;
    pStatistics->usableCount = (CSC_UINT)0;
    pStatistics->regularAllocationFailureCount = (CSC_UINT)0;
    pStatistics->zeroAllocationFailureCount = (CSC_UINT)0;
    pStatistics->releaseFailureCount = (CSC_UINT)0;
    pStatistics->usableFailureCount = (CSC_UINT)0;
    pStatistics->simulatedRegularAllocationFailureCount = (CSC_UINT)0;
    pStatistics->simulatedZeroAllocationFailureCount = (CSC_UINT)0;
    pStatistics->simulatedUsableFailureCount = (CSC_UINT)0;

    return CSC_STATUS_SUCCESS;
}


static CSC_STATUS CSCMETHOD CSC_TestAllocatorZeroMemory(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocator* CONST pThis)
{
    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pThis->baseInterface.pIBaseInterfaceVirtualTable = (CONST CSC_IBaseInterfaceVirtualTable*)NULL;
    pThis->allocatorInterface.pIAllocatorVirtualTable = (CONST CSC_IAllocatorVirtualTable*)NULL;

    pThis->countdownData.usableCountdown = (CSC_SIZE_T)0;
    pThis->countdownData.allocationCountdown = (CSC_SIZE_T)0;

    pThis->initialized = (CSC_BOOLEAN)FALSE;

    pThis->pIAllocator = (CONST CSC_IAllocator*)NULL;

    return CSC_TestAllocatorResetStatisticsImpl(&pThis->statistics);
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
    CSC_PVOID pBuffer;
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return (CSC_PVOID)NULL;
    }

    if (!pThis->countdownData.allocationCountdown)
    {
        ++pThis->statistics.simulatedRegularAllocationFailureCount;
        return (CSC_PVOID)NULL;
    }

    pBuffer = CSC_IAllocatorAlloc(pThis->pIAllocator, size);

    if (pBuffer)
    {
        if (pThis->countdownData.allocationCountdown != CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE)
        {
            --pThis->countdownData.allocationCountdown;
        }

        ++pThis->statistics.regularAllocationCount;
        ++pThis->statistics.relativeAllocationCount;
        ++pThis->statistics.absoluteAllocationCount;
    }
    else
    {
        ++pThis->statistics.regularAllocationFailureCount;
    }

    return pBuffer;
}

CSC_PVOID CSCMETHOD CSC_TestAllocatorAllocZero(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    CSC_PVOID pBuffer;
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return (CSC_PVOID)NULL;
    }

    if (!pThis->countdownData.allocationCountdown)
    {
        ++pThis->statistics.simulatedZeroAllocationFailureCount;
        return (CSC_PVOID)NULL;
    }

    pBuffer = CSC_IAllocatorAllocZero(pThis->pIAllocator, size);

    if (pBuffer)
    {
        if (pThis->countdownData.allocationCountdown != CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE)
        {
            --pThis->countdownData.allocationCountdown;
        }

        ++pThis->statistics.zeroAllocationCount;
        ++pThis->statistics.relativeAllocationCount;
        ++pThis->statistics.absoluteAllocationCount;
    }
    else
    {
        ++pThis->statistics.zeroAllocationFailureCount;
    }

    return pBuffer;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorFree(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_PVOID pMemoryBlock, _In_ CONST CSC_SIZE_T size)
{
    CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status == CSC_STATUS_SUCCESS)
    {
        status = CSC_IAllocatorFree(pThis->pIAllocator, pMemoryBlock, size);

        if (status == CSC_STATUS_SUCCESS)
        {
            ++pThis->statistics.releaseCount;
            --pThis->statistics.relativeAllocationCount;
        }
        else
        {
            ++pThis->statistics.releaseFailureCount;
        }
    }

    return status;
}


CSC_BOOLEAN CSCMETHOD CSC_TestAllocatorIsUsable(_Inout_ CSC_TestAllocator* CONST pThis)
{
    CSC_BOOLEAN usable;
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return (CSC_BOOLEAN)FALSE;
    }

    if (!pThis->countdownData.usableCountdown)
    {
        ++pThis->statistics.simulatedUsableFailureCount;
        return (CSC_BOOLEAN)FALSE;
    }

    usable = CSC_IAllocatorIsUsable(pThis->pIAllocator);

    if (usable)
    {
        if (pThis->countdownData.usableCountdown != CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE)
        {
            --pThis->countdownData.usableCountdown;
        }

        ++pThis->statistics.usableCount;
    }
    else
    {
        ++pThis->statistics.usableFailureCount;
    }

    return usable;
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorSetUsableCountdown(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T usableCountdown)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        pThis->countdownData.usableCountdown = usableCountdown;
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorSetAllocationCountdown(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T allocationCountdown)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        pThis->countdownData.allocationCountdown = allocationCountdown;
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorSetCountdowns(_Inout_ CSC_TestAllocator* CONST pThis, _In_ CONST CSC_SIZE_T usableCountdown, _In_ CONST CSC_SIZE_T allocationCountdown)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        pThis->countdownData.usableCountdown = usableCountdown;
        pThis->countdownData.allocationCountdown = allocationCountdown;

        return CSC_STATUS_SUCCESS;
    }
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorResetUsableCountdown(_Inout_ CSC_TestAllocator* CONST pThis)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        pThis->countdownData.usableCountdown = CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE;
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorResetAllocationCountdown(_Inout_ CSC_TestAllocator* CONST pThis)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        pThis->countdownData.allocationCountdown = CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE;
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorResetCountdowns(_Inout_ CSC_TestAllocator* CONST pThis)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        pThis->countdownData.usableCountdown = CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE;
        pThis->countdownData.allocationCountdown = CSC_TEST_ALLOCATOR_COUNTDOWN_INFINITE;

        return CSC_STATUS_SUCCESS;
    }
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorResetStatistics(_Inout_ CSC_TestAllocator* CONST pThis)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        return CSC_TestAllocatorResetStatisticsImpl(&pThis->statistics);
    }
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorIsValid(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    if (!pThis || !pThis->initialized || pThis->baseInterface.pIBaseInterfaceVirtualTable != &g_testAllocatorVirtualTable.baseInterfaceVTable || pThis->allocatorInterface.pIAllocatorVirtualTable != &g_testAllocatorVirtualTable.allocatorInterfaceVTable || !pThis->pIAllocator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_STATUS_SUCCESS;
    }
}


CSC_STATUS CSCMETHOD CSC_TestAllocatorQueryCountdowns(_In_ CONST CSC_TestAllocator* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorCountdownData* CONST pCountdowns)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!pCountdowns)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        *pCountdowns = pThis->countdownData;
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_TestAllocatorQueryStatistics(_In_ CONST CSC_TestAllocator* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_TestAllocatorStatistics* CONST pStatistics)
{
    CONST CSC_STATUS status = CSC_TestAllocatorIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!pStatistics)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        *pStatistics = pThis->statistics;
        return CSC_STATUS_SUCCESS;
    }
}


CSC_IBaseInterface* CSCMETHOD CSC_TestAllocatorGetIBaseInterface(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return (CSC_IBaseInterface*)((CSC_TestAllocatorIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : &pThis->baseInterface);
}

CSC_IAllocator* CSCMETHOD CSC_TestAllocatorGetIAllocator(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return (CSC_IAllocator*)((CSC_TestAllocatorIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : &pThis->allocatorInterface);
}

CSC_IAllocator* CSCMETHOD CSC_TestAllocatorGetInnerAllocator(_In_ CONST CSC_TestAllocator* CONST pThis)
{
    return (CSC_IAllocator*)((CSC_TestAllocatorIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : pThis->pIAllocator);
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
    return CSC_TestAllocatorIsValid((CONST CSC_TestAllocator* CONST)CSC_TestAllocatorIAllocatorGetObjectPointer(pThis));
}

static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorCleanup(_Inout_ CSC_IAllocator* CONST pThis)
{
    return CSC_TestAllocatorIsValid((CONST CSC_TestAllocator* CONST)CSC_TestAllocatorIAllocatorGetObjectPointer(pThis));
}

static CSC_PVOID CSCMETHOD CSC_TestAllocatorIAllocatorAlloc(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    CSC_TestAllocator* CONST pTestAllocator = (CSC_TestAllocator* CONST)CSC_TestAllocatorIAllocatorGetObjectPointer(pThis);

    if (!pTestAllocator)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_TestAllocatorAlloc(pTestAllocator, size);
    }
}

static CSC_PVOID CSCMETHOD CSC_TestAllocatorIAllocatorAllocZero(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_SIZE_T size)
{
    CSC_TestAllocator* CONST pTestAllocator = (CSC_TestAllocator* CONST)CSC_TestAllocatorIAllocatorGetObjectPointer(pThis);

    if (!pTestAllocator)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_TestAllocatorAllocZero(pTestAllocator, size);
    }
}

static CSC_STATUS CSCMETHOD CSC_TestAllocatorIAllocatorFree(_Inout_ CONST CSC_IAllocator* CONST pThis, _In_ CONST CSC_PVOID pMemoryBlock, _In_ CONST CSC_SIZE_T size)
{
    CSC_TestAllocator* CONST pTestAllocator = (CSC_TestAllocator* CONST)CSC_TestAllocatorIAllocatorGetObjectPointer(pThis);

    if (!pTestAllocator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_TestAllocatorFree(pTestAllocator, pMemoryBlock, size);
    }
}

static CSC_BOOLEAN CSCMETHOD CSC_TestAllocatorIAllocatorIsUsable(_Inout_ CONST CSC_IAllocator* CONST pThis)
{
    CSC_TestAllocator* CONST pTestAllocator = (CSC_TestAllocator* CONST)CSC_TestAllocatorIAllocatorGetObjectPointer(pThis);

    if (!pTestAllocator)
    {
        return (CSC_BOOLEAN)FALSE;
    }
    else
    {
        return CSC_TestAllocatorIsUsable(pTestAllocator);
    }
}