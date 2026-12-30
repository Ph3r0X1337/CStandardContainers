#include "DynamicArray.h"
#include "../../Interfaces/IBaseInterface.h"
#include "../../Utils/MemoryUtils.h"

/* Definition of container limits and behaviour based on the data bus address width. */
/* Architectures with an address width of 32 bits or more share the same restrictions in maximum size. */
#if CSC_ADDRESS_BUS_WIDTH_DATA < CSC_ADDRESS_BUS_WIDTH_DATA_32BIT
#define CSC_DYNAMIC_ARRAY_MINIMUM_SPACE (CSC_SIZE_T)0x10
#define CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE (CSC_SIZE_T)0x4000
#define CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD (CSC_SIZE_T)0x100
#define CSC_DYNAMIC_ARRAY_CALCULATION_ERROR (CSC_SIZE_T)-1
#else
#define CSC_DYNAMIC_ARRAY_MINIMUM_SPACE (CSC_SIZE_T)0x10
#define CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE (CSC_SIZE_T)0x40000000
#define CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD (CSC_SIZE_T)0x10000
#define CSC_DYNAMIC_ARRAY_CALCULATION_ERROR (CSC_SIZE_T)-1
#endif

typedef struct S_CSC_DynamicArrayVirtualTable
{
    CSC_IBaseInterfaceVirtualTable baseInterfaceVTable;
    CSC_IContainerVirtualTable containerInterfaceVTable;
    CSC_IIterableVirtualTable iterableInterfaceVTable;
} CSC_DynamicArrayVirtualTable;

static CSC_PCVOID CSCMETHOD CSC_DynamicArrayIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType);

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerInitialize(_Inout_ CONST CSC_PVOID pMemoryBaseAddress, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_IAllocator* CONST pIAllocator);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerErase(_Inout_ CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerDestroy(_Inout_ CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerCopy(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_IContainer* CONST pSrc);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerMove(_Inout_ CSC_IContainer* CONST pThis, _Inout_ CSC_IContainer* CONST pSrc);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerInsertRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerRemoveRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerSwapValues(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T secondIndex);
static CSC_PVOID CSCMETHOD CSC_DynamicArrayIContainerAccessElement(_In_ CONST CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T index);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerIsValid(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerIsEmpty(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerIsElementContainer(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIContainerGetSize(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIContainerGetElementSize(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIContainerGetMaxElements(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_IAllocator* CSCMETHOD CSC_DynamicArrayIContainerGetIAllocator(_In_ CONST CSC_IContainer* CONST pThis);
static CONST CSC_IContainerVirtualTable* CSCMETHOD CSC_DynamicArrayIContainerGetNestedContainerVTable(_In_ CONST CSC_IContainer* CONST pThis);

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIIterableRegisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayIIterableUnregisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator);
static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableFirstElement(_In_ CONST CSC_IIterable* CONST pThis);
static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableNextElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement);
static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableLastElement(_In_ CONST CSC_IIterable* CONST pThis);
static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterablePreviousElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement);
static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableGetElementAt(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T index, _In_opt_ CONST CSC_SIZE_T currentIndex, _In_opt_ CONST CSC_PCVOID pCurrentElement);
static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIIterableGetElementCount(_In_ CONST CSC_IIterable* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIIterableGetElementSize(_In_ CONST CSC_IIterable* CONST pThis);

static CONST CSC_DynamicArrayVirtualTable g_dynamicArrayVirtualTable =
{
    {
        CSC_DynamicArrayIBaseInterfaceGetInterface
    },
    {
        CSC_DynamicArrayIContainerInitialize,
        CSC_DynamicArrayIContainerErase,
        CSC_DynamicArrayIContainerDestroy,
        CSC_DynamicArrayIContainerCopy,
        CSC_DynamicArrayIContainerMove,
        CSC_DynamicArrayIContainerInsertRange,
        CSC_DynamicArrayIContainerRemoveRange,
        CSC_DynamicArrayIContainerSwapValues,
        CSC_DynamicArrayIContainerAccessElement,
        CSC_DynamicArrayIContainerIsValid,
        CSC_DynamicArrayIContainerIsEmpty,
        CSC_DynamicArrayIContainerIsElementContainer,
        CSC_DynamicArrayIContainerGetSize,
        CSC_DynamicArrayIContainerGetElementSize,
        CSC_DynamicArrayIContainerGetMaxElements,
        CSC_DynamicArrayIContainerGetIAllocator,
        CSC_DynamicArrayIContainerGetNestedContainerVTable
    },
    {
        CSC_DynamicArrayIIterableRegisterIterator,
        CSC_DynamicArrayIIterableUnregisterIterator,
        CSC_DynamicArrayIIterableFirstElement,
        CSC_DynamicArrayIIterableNextElement,
        CSC_DynamicArrayIIterableLastElement,
        CSC_DynamicArrayIIterablePreviousElement,
        CSC_DynamicArrayIIterableGetElementAt,
        CSC_DynamicArrayIIterableGetElementCount,
        CSC_DynamicArrayIIterableGetElementSize
    }
};


static CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeCopyImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_DynamicArray* CONST pSrc, _In_ CONST CSC_BOOLEAN useInitReserve);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeArrayImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_PCVOID pElements, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_opt_ CONST CSC_IContainerVirtualTable* CONST pNestedContainerVTable, _In_ CONST CSC_BOOLEAN useInitReserve);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayZeroMemory(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_DynamicArray* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayResizeImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pDefaultValue, _In_ CONST CSC_BOOLEAN reserve, _In_ CONST CSC_BOOLEAN shrink);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayPopImpl(_Inout_ CSC_DynamicArray* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_opt_) CONST CSC_PVOID pValue, _In_ CONST CSC_BOOLEAN shrink, _In_ CONST CSC_BOOLEAN front);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayFillImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pValue);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayInsertRangeImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements, _In_ CONST CSC_BOOLEAN useInitReserve);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayRemoveImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_BOOLEAN shrink);
static CSC_STATUS CSCMETHOD CSC_DynamicArrayRemoveRangeImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_BOOLEAN shrink);


static CSC_SIZE_T CSCAPI CSC_DynamicArrayCalculateAllocReserve(_In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_SIZE_T numOfElements)
{
    CONST CSC_SIZE_T requestedSize = elementSize * numOfElements;
    CSC_SIZE_T calculatedSize = (CSC_DYNAMIC_ARRAY_MINIMUM_SPACE >> (CSC_SIZE_T)1);

    if (!numOfElements || !elementSize)
    {
        return CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;
    }

    if (elementSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE || numOfElements > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / elementSize)
    {
        return CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;
    }

    if (requestedSize >= CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE)
    {
        return CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE;
    }

    if (requestedSize < (CSC_DYNAMIC_ARRAY_MINIMUM_SPACE >> (CSC_SIZE_T)1))
    {
        return CSC_DYNAMIC_ARRAY_MINIMUM_SPACE;
    }

    if (requestedSize >= CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD)
    {
        calculatedSize = (requestedSize & (~(CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD - (CSC_SIZE_T)1))) + (CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD << (CSC_SIZE_T)1);

        return (calculatedSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE) ? CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE : calculatedSize;
    }
    else
    {
        while (calculatedSize < requestedSize)
        {
            calculatedSize = calculatedSize << (CSC_SIZE_T)1;
        }

        return calculatedSize << (CSC_SIZE_T)1;
    }
}

static CSC_SIZE_T CSCAPI CSC_DynamicArrayCalculateRequestResize(_In_ CONST CSC_DynamicArray* CONST pDynamicArray, _In_ CONST CSC_SIZE_T numOfReserveElements, _In_ CONST CSC_BOOLEAN reserve, _In_ CONST CSC_BOOLEAN shrink)
{
    CSC_SIZE_T requestedSize, calculatedReserve, elementsToReserve;

    if (CSC_DynamicArrayIsValid(pDynamicArray) != CSC_STATUS_SUCCESS || numOfReserveElements > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / pDynamicArray->elementSize)
    {
        return CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;
    }

    if (!shrink && ((reserve) ? (numOfReserveElements <= pDynamicArray->elementCount) : (numOfReserveElements == pDynamicArray->elementCount)))
    {
        return pDynamicArray->reservedSpace;
    }

    elementsToReserve = (reserve && numOfReserveElements < pDynamicArray->elementCount) ? pDynamicArray->elementCount : numOfReserveElements;

    if (!elementsToReserve)
    {
        return (CSC_SIZE_T)0;
    }

    requestedSize = pDynamicArray->elementSize * elementsToReserve;

    if (requestedSize >= CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE)
    {
        return CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE;
    }

    if (requestedSize < (CSC_DYNAMIC_ARRAY_MINIMUM_SPACE >> (CSC_SIZE_T)1))
    {
        return CSC_DYNAMIC_ARRAY_MINIMUM_SPACE;
    }

    if (requestedSize >= CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD)
    {
        return (requestedSize & (~(CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD - (CSC_SIZE_T)1))) + CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD;
    }
    else
    {
        calculatedReserve = CSC_DYNAMIC_ARRAY_MINIMUM_SPACE;

        while (calculatedReserve < requestedSize)
        {
            calculatedReserve = calculatedReserve << (CSC_SIZE_T)1;
        }

        return calculatedReserve;
    }
}

static CSC_SIZE_T CSCAPI CSC_DynamicArrayCalculatePushSize(_In_ CONST CSC_DynamicArray* CONST pDynamicArray)
{
    CSC_SIZE_T requestedSize;

    if (CSC_DynamicArrayIsValid(pDynamicArray) != CSC_STATUS_SUCCESS)
    {
        return CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;
    }

    requestedSize = pDynamicArray->elementSize * (pDynamicArray->elementCount + (CSC_SIZE_T)1);

    if (requestedSize <= pDynamicArray->reservedSpace)
    {
        return pDynamicArray->reservedSpace;
    }
    else
    {
        return CSC_DynamicArrayCalculateRequestResize(pDynamicArray, pDynamicArray->elementCount + (CSC_SIZE_T)1, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE);
    }
}

static CSC_SIZE_T CSCAPI CSC_DynamicArrayCalculatePopSize(_In_ CONST CSC_DynamicArray* CONST pDynamicArray)
{
    CSC_SIZE_T requestedSize;

    if (CSC_DynamicArrayIsValid(pDynamicArray) != CSC_STATUS_SUCCESS || !pDynamicArray->elementCount || !pDynamicArray->reservedSpace || !pDynamicArray->pData)
    {
        return CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;
    }

    requestedSize = pDynamicArray->elementSize * (pDynamicArray->elementCount - (CSC_SIZE_T)1);

    if (requestedSize >= pDynamicArray->reservedSpace)
    {
        return CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;
    }

    if (!requestedSize)
    {
        return requestedSize;
    }

    if (requestedSize >= CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE)
    {
        return CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE;
    }

    if (requestedSize < (CSC_DYNAMIC_ARRAY_MINIMUM_SPACE >> (CSC_SIZE_T)2))
    {
        return CSC_DYNAMIC_ARRAY_MINIMUM_SPACE;
    }

    if (pDynamicArray->reservedSpace > (CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD << (CSC_SIZE_T)1))
    {
        if (pDynamicArray->reservedSpace - requestedSize > CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD)
        {
            return pDynamicArray->reservedSpace - CSC_DYNAMIC_ARRAY_LINEAR_ALLOCATION_THRESHOLD;
        }
        else
        {
            return pDynamicArray->reservedSpace;
        }
    }
    else
    {
        if (requestedSize < (pDynamicArray->reservedSpace >> (CSC_SIZE_T)2))
        {
            return pDynamicArray->reservedSpace >> (CSC_SIZE_T)1;
        }
        else
        {
            return pDynamicArray->reservedSpace;
        }
    }
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayInitialize(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_opt_ CONST CSC_IContainerVirtualTable* CONST pNestedContainerVTable)
{
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status == CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayZeroMemory(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!elementSize || elementSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE || !CSC_IAllocatorIsUsable(pIAllocator))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pThis->baseInterface.pIBaseInterfaceVirtualTable = &g_dynamicArrayVirtualTable.baseInterfaceVTable;
    pThis->containerInterface.pIContainerVirtualTable = &g_dynamicArrayVirtualTable.containerInterfaceVTable;
    pThis->iterableInterface.pIIterableVirtualTable = &g_dynamicArrayVirtualTable.iterableInterfaceVTable;

    pThis->elementSize = elementSize;
    pThis->elementCount = (CSC_SIZE_T)0;
    pThis->reservedSpace = (CSC_SIZE_T)0;
    pThis->pData = (CSC_PVOID)NULL;

    pThis->pIIterator = (CSC_IIterator*)NULL;
    pThis->pIAllocator = pIAllocator;

    pThis->pNestedContainerVTable = pNestedContainerVTable;

    return CSC_STATUS_SUCCESS;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeSize(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pDefaultValue, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_opt_ CONST CSC_IContainerVirtualTable* CONST pNestedContainerVTable)
{
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status == CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!elementSize || elementSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE || numOfElements > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / elementSize || !pIAllocator || (numOfElements && pNestedContainerVTable && !pDefaultValue))
    {
        CSC_DynamicArrayZeroMemory(pThis);
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInitialize(pThis, elementSize, pIAllocator, pNestedContainerVTable);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayFillImpl(pThis, numOfElements, pDefaultValue);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(pThis);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeCopy(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_DynamicArray* CONST pSrc)
{
    return CSC_DynamicArrayInitializeCopyImpl(pThis, pSrc, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeCopyImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_DynamicArray* CONST pSrc, _In_ CONST CSC_BOOLEAN useInitReserve)
{
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status == CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (CSC_DynamicArrayIsValid(pSrc) != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayZeroMemory(pThis);
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pSrc->elementCount)
    {
        status = CSC_DynamicArrayInitializeArrayImpl(pThis, pSrc->elementSize, pSrc->elementCount, (CSC_PCVOID)pSrc->pData, pSrc->pIAllocator, pSrc->pNestedContainerVTable, useInitReserve);
    }
    else
    {
        status = CSC_DynamicArrayInitialize(pThis, pSrc->elementSize, pSrc->pIAllocator, pSrc->pNestedContainerVTable);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeArray(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_PCVOID pElements, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_opt_ CONST CSC_IContainerVirtualTable* CONST pNestedContainerVTable)
{
    return CSC_DynamicArrayInitializeArrayImpl(pThis, elementSize, numOfElements, pElements, pIAllocator, pNestedContainerVTable, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayInitializeArrayImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_PCVOID pElements, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_opt_ CONST CSC_IContainerVirtualTable* CONST pNestedContainerVTable, _In_ CONST CSC_BOOLEAN useInitReserve)
{
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status == CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!elementSize || elementSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE || numOfElements > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / elementSize || !pIAllocator || (numOfElements && pNestedContainerVTable && !pElements))
    {
        CSC_DynamicArrayZeroMemory(pThis);
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInitialize(pThis, elementSize, pIAllocator, pNestedContainerVTable);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayInsertRangeImpl(pThis, (CSC_SIZE_T)0, numOfElements, pElements, useInitReserve);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(pThis);
    }

    return status;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayResize(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pDefaultValue)
{
    CSC_SIZE_T oldSize, oldReserve;
    CSC_PVOID pOldData;
    CSC_STATUS status;
    CSC_DynamicArray arrayBuffer;

    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pNestedContainerVTable)
    {
        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)TRUE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        status = CSC_DynamicArrayResizeImpl(&arrayBuffer, numOfElements, pDefaultValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        oldSize = pThis->elementCount;
        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->elementCount = arrayBuffer.elementCount;
        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.elementCount = oldSize;
        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            if (oldSize > pThis->elementCount)
            {
                CSC_IIteratorOnRemoval(pThis->pIIterator, pThis->elementCount, oldSize - pThis->elementCount, pThis->elementCount);
            }
            else if (oldSize < pThis->elementCount)
            {
                CSC_IIteratorOnInsertion(pThis->pIIterator, oldSize, pThis->elementCount - oldSize, pThis->elementCount);
            }
            else
            {
                CSC_IIteratorUpdateIteration(pThis->pIIterator);
            }
        }

        return CSC_STATUS_SUCCESS;
    }
    else
    {
        return CSC_DynamicArrayResizeImpl(pThis, numOfElements, pDefaultValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayLazyResize(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pDefaultValue)
{
    CSC_SIZE_T oldSize, oldReserve, allocationSize;
    CSC_PVOID pOldData;
    CSC_STATUS status;
    CSC_DynamicArray arrayBuffer;

    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pNestedContainerVTable)
    {
        status = CSC_DynamicArrayIsValid(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        allocationSize = CSC_DynamicArrayCalculateRequestResize(pThis, numOfElements, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);

        if (allocationSize == CSC_DYNAMIC_ARRAY_CALCULATION_ERROR)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }

        if (allocationSize <= pThis->reservedSpace)
        {
            return CSC_DynamicArrayResizeImpl(pThis, numOfElements, pDefaultValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)TRUE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        status = CSC_DynamicArrayResizeImpl(&arrayBuffer, numOfElements, pDefaultValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        oldSize = pThis->elementCount;
        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->elementCount = arrayBuffer.elementCount;
        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.elementCount = oldSize;
        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            if (oldSize > pThis->elementCount)
            {
                CSC_IIteratorOnRemoval(pThis->pIIterator, pThis->elementCount, oldSize - pThis->elementCount, pThis->elementCount);
            }
            else if (oldSize < pThis->elementCount)
            {
                CSC_IIteratorOnInsertion(pThis->pIIterator, oldSize, pThis->elementCount - oldSize, pThis->elementCount);
            }
            else
            {
                CSC_IIteratorUpdateIteration(pThis->pIIterator);
            }
        }

        return CSC_STATUS_SUCCESS;
    }
    else
    {
        return CSC_DynamicArrayResizeImpl(pThis, numOfElements, pDefaultValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayReserve(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements)
{
    CSC_SIZE_T oldReserve;
    CSC_PVOID pOldData;
    CSC_STATUS status;
    CSC_DynamicArray arrayBuffer;

    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pNestedContainerVTable)
    {
        status = CSC_DynamicArrayIsValid(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        if (numOfElements <= pThis->reservedSpace / pThis->elementSize)
        {
            return CSC_STATUS_SUCCESS;
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)TRUE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        status = CSC_DynamicArrayResizeImpl(&arrayBuffer, numOfElements, (CSC_PCVOID)NULL, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pThis->pIIterator);
        }

        return CSC_STATUS_SUCCESS;
    }
    else
    {
        return CSC_DynamicArrayResizeImpl(pThis, numOfElements, (CSC_PCVOID)NULL, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayShrinkToFit(_Inout_ CSC_DynamicArray* CONST pThis)
{
    CSC_SIZE_T oldReserve, allocationSize;
    CSC_PVOID pOldData;
    CSC_STATUS status;
    CSC_DynamicArray arrayBuffer;

    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pNestedContainerVTable)
    {
        status = CSC_DynamicArrayIsValid(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        allocationSize = CSC_DynamicArrayCalculateRequestResize(pThis, pThis->elementCount, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)TRUE);

        if (allocationSize == CSC_DYNAMIC_ARRAY_CALCULATION_ERROR)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }

        if (allocationSize >= pThis->reservedSpace)
        {
            return CSC_STATUS_SUCCESS;
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        status = CSC_DynamicArrayResizeImpl(&arrayBuffer, arrayBuffer.elementCount, (CSC_PCVOID)NULL, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)TRUE);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pThis->pIIterator);
        }

        return CSC_STATUS_SUCCESS;
    }
    else
    {
        return CSC_DynamicArrayResizeImpl(pThis, pThis->elementCount, (CSC_PCVOID)NULL, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)TRUE);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayResizeImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pDefaultValue, _In_ CONST CSC_BOOLEAN reserve, _In_ CONST CSC_BOOLEAN shrink)
{
    CSC_PVOID pNewData;
    CSC_DynamicArray snapshot;
    CSC_IContainer* pIteratorIContainer;
    CSC_IContainer* pIteratorIContainerSrc;
    CONST CSC_IContainer* pDefaultValueIContainer;
    CSC_SIZE_T allocationSize, iterator, defaultValueElementSize;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    snapshot = *pThis;

    if (!reserve && numOfElements > snapshot.elementCount && snapshot.pNestedContainerVTable && !pDefaultValue)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    allocationSize = CSC_DynamicArrayCalculateRequestResize(pThis, numOfElements, reserve, shrink);

    if (allocationSize == CSC_DYNAMIC_ARRAY_CALCULATION_ERROR)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (reserve)
    {
        if ((shrink) ? (allocationSize >= snapshot.reservedSpace) : (allocationSize <= snapshot.reservedSpace))
        {
            return CSC_STATUS_SUCCESS;
        }
    }
    else
    {
        if ((shrink) ? (allocationSize == snapshot.reservedSpace) : (allocationSize <= snapshot.reservedSpace))
        {
            if (numOfElements > snapshot.elementCount)
            {
                if (snapshot.pNestedContainerVTable)
                {
                    pDefaultValueIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pDefaultValue, csc_bit_IContainer);

                    if (!pDefaultValueIContainer || pDefaultValueIContainer->pIContainerVirtualTable != snapshot.pNestedContainerVTable)
                    {
                        return CSC_STATUS_INVALID_PARAMETER;
                    }

                    defaultValueElementSize = snapshot.pNestedContainerVTable->pGetElementSize(pDefaultValueIContainer);

                    if (!defaultValueElementSize)
                    {
                        return CSC_STATUS_INVALID_PARAMETER;
                    }

                    CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * snapshot.elementCount), snapshot.elementSize * (numOfElements - snapshot.elementCount));

                    for (iterator = snapshot.elementCount; iterator < numOfElements; ++iterator)
                    {
                        status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), defaultValueElementSize, snapshot.pIAllocator);

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            --iterator;
                            break;
                        }

                        pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, pDefaultValueIContainer);

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            break;
                        }
                    }

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        while (iterator >= snapshot.elementCount && iterator < numOfElements)
                        {
                            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                            snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                            if (iterator == snapshot.elementCount)
                            {   
                                break;
                            }

                            --iterator;
                        }

                        return status;
                    }
                }
                else
                {
                    if (pDefaultValue)
                    {
                        if (snapshot.elementSize == (CSC_SIZE_T)1)
                        {
                            status = CSC_MemoryUtilsSetMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementCount), *(CONST CSC_BYTE* CONST)pDefaultValue, numOfElements - snapshot.elementCount);
                        }
                        else
                        {
                            status = CSC_MemoryUtilsSetArrayValue((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * snapshot.elementCount), pDefaultValue, snapshot.elementSize, numOfElements - snapshot.elementCount);
                        }
                    }
                    else
                    {
                        status = CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * snapshot.elementCount), snapshot.elementSize * (numOfElements - snapshot.elementCount));
                    }

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }

                pThis->elementCount = numOfElements;

                if (snapshot.pIIterator)
                {
                    CSC_IIteratorOnInsertion(snapshot.pIIterator, snapshot.elementCount, numOfElements - snapshot.elementCount, numOfElements);
                }
            }
            else if (numOfElements < snapshot.elementCount)
            {
                if (snapshot.pNestedContainerVTable)
                {
                    for (iterator = numOfElements; iterator < snapshot.elementCount; ++iterator)
                    {
                        pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
                    }
                }

                pThis->elementCount = numOfElements;

                if (snapshot.pIIterator)
                {
                    CSC_IIteratorOnRemoval(snapshot.pIIterator, numOfElements, snapshot.elementCount - numOfElements, numOfElements);
                }
            }

            return CSC_STATUS_SUCCESS;
        }
    }

    if (!CSC_IAllocatorIsUsable(snapshot.pIAllocator))
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }

    if (!allocationSize || (!reserve && !numOfElements))
    {
        if (snapshot.pData)
        {
            status = CSC_DynamicArrayErase(pThis);
        }

        return status;
    }

    pNewData = CSC_IAllocatorAlloc(snapshot.pIAllocator, allocationSize);

    if (!pNewData)
    {
        return CSC_STATUS_MEMORY_NOT_ALLOCATED;
    }

    if (snapshot.pData)
    {
        if (reserve || numOfElements == snapshot.elementCount)
        {
            if (snapshot.pNestedContainerVTable)
            {
                CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * snapshot.elementCount);

                for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
                {
                    pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        --iterator;
                        break;
                    }

                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        break;
                    }
                }

                if (status != CSC_STATUS_SUCCESS)
                {
                    while (iterator >= (CSC_SIZE_T)0 && iterator < snapshot.elementCount)
                    {
                        pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                        if (!iterator)
                        {
                            break;
                        }

                        --iterator;
                    }
                }
                else
                {
                    for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
                    {
                        pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainerSrc);
                    }
                }
            }
            else
            {
                status = CSC_MemoryUtilsCopyMemory(pNewData, (CSC_PCVOID)snapshot.pData, snapshot.elementSize * snapshot.elementCount);
            }
        }
        else
        {
            if (numOfElements > snapshot.elementCount)
            {
                if (snapshot.pNestedContainerVTable)
                {
                    pDefaultValueIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pDefaultValue, csc_bit_IContainer);

                    if (!pDefaultValueIContainer || pDefaultValueIContainer->pIContainerVirtualTable != snapshot.pNestedContainerVTable)
                    {
                        CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                        return CSC_STATUS_INVALID_PARAMETER;
                    }

                    defaultValueElementSize = snapshot.pNestedContainerVTable->pGetElementSize(pDefaultValueIContainer);

                    if (!defaultValueElementSize)
                    {
                        CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                        return CSC_STATUS_INVALID_PARAMETER;
                    }

                    CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * numOfElements);

                    for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
                    {
                        pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            --iterator;
                            break;
                        }

                        pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            break;
                        }
                    }

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        while (iterator >= (CSC_SIZE_T)0 && iterator < snapshot.elementCount)
                        {
                            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                            snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                            if (!iterator)
                            {
                                break;
                            }

                            --iterator;
                        }
                    }
                    else
                    {
                        for (iterator = snapshot.elementCount; iterator < numOfElements; ++iterator)
                        {
                            status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), defaultValueElementSize, snapshot.pIAllocator);

                            if (status != CSC_STATUS_SUCCESS)
                            {
                                --iterator;
                                break;
                            }

                            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                            status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, pDefaultValueIContainer);

                            if (status != CSC_STATUS_SUCCESS)
                            {
                                break;
                            }
                        }

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            while (iterator >= (CSC_SIZE_T)0 && iterator < numOfElements)
                            {
                                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                                snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                                if (!iterator)
                                {
                                    break;
                                }

                                --iterator;
                            }
                        }
                        else
                        {
                            for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
                            {
                                pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                                snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainerSrc);
                            }
                        }
                    }
                }
                else
                {
                    status = CSC_MemoryUtilsCopyMemory(pNewData, (CSC_PCVOID)snapshot.pData, snapshot.elementSize * snapshot.elementCount);

                    if (status == CSC_STATUS_SUCCESS)
                    {
                        if (pDefaultValue)
                        {
                            if (snapshot.elementSize == (CSC_SIZE_T)1)
                            {
                                status = CSC_MemoryUtilsSetMemory((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementCount), *(CONST CSC_BYTE* CONST)pDefaultValue, numOfElements - snapshot.elementCount);
                            }
                            else
                            {
                                status = CSC_MemoryUtilsSetArrayValue((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * snapshot.elementCount), pDefaultValue, snapshot.elementSize, numOfElements - snapshot.elementCount);
                            }
                        }
                        else
                        {
                            status = CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * snapshot.elementCount), snapshot.elementSize * (numOfElements - snapshot.elementCount));
                        }
                    }
                }
            }
            else if (numOfElements < snapshot.elementCount)
            {
                if (snapshot.pNestedContainerVTable)
                {
                    CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * numOfElements);

                    for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
                    {
                        pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            --iterator;
                            break;
                        }

                        pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                        if (status != CSC_STATUS_SUCCESS)
                        {
                            break;
                        }
                    }

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        while (iterator >= (CSC_SIZE_T)0 && iterator < numOfElements)
                        {
                            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                            snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                            if (!iterator)
                            {
                                break;
                            }

                            --iterator;
                        }
                    }
                    else
                    {
                        for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
                        {
                            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                            snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
                        }
                    }
                }
                else
                {
                    status = CSC_MemoryUtilsCopyMemory(pNewData, (CSC_PCVOID)snapshot.pData, snapshot.elementSize * numOfElements);
                }
            }
        }

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
            return status;
        }

        CSC_IAllocatorFree(snapshot.pIAllocator, snapshot.pData, snapshot.reservedSpace);
    }
    else if (!reserve)
    {
        if (snapshot.pNestedContainerVTable)
        {
            pDefaultValueIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pDefaultValue, csc_bit_IContainer);

            if (!pDefaultValueIContainer || pDefaultValueIContainer->pIContainerVirtualTable != snapshot.pNestedContainerVTable)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return CSC_STATUS_INVALID_PARAMETER;
            }

            defaultValueElementSize = snapshot.pNestedContainerVTable->pGetElementSize(pDefaultValueIContainer);

            if (!defaultValueElementSize)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return CSC_STATUS_INVALID_PARAMETER;
            }

            CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * numOfElements);

            for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
            {
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), defaultValueElementSize, snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    --iterator;
                    break;
                }

                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, pDefaultValueIContainer);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                while (iterator >= (CSC_SIZE_T)0 && iterator < numOfElements)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }
        else
        {
            if (pDefaultValue)
            {
                if (snapshot.elementSize == (CSC_SIZE_T)1)
                {
                    status = CSC_MemoryUtilsSetMemory(pNewData, *(CONST CSC_BYTE* CONST)pDefaultValue, numOfElements);
                }
                else
                {
                    status = CSC_MemoryUtilsSetArrayValue(pNewData, pDefaultValue, snapshot.elementSize, numOfElements);
                }
            }
            else
            {
                status = CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * numOfElements);
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }
    }

    pThis->pData = pNewData;
    pThis->reservedSpace = allocationSize;

    if (!reserve)
    {
        pThis->elementCount = numOfElements;

        if (snapshot.pIIterator)
        {
            if (numOfElements > snapshot.elementCount)
            {
                CSC_IIteratorOnInsertion(snapshot.pIIterator, snapshot.elementCount, numOfElements - snapshot.elementCount, numOfElements);
            }
            else if (numOfElements < snapshot.elementCount)
            {
                CSC_IIteratorOnRemoval(snapshot.pIIterator, numOfElements, snapshot.elementCount - numOfElements, numOfElements);
            }
            else
            {
                CSC_IIteratorUpdateIteration(snapshot.pIIterator);
            }
        }
    }
    else if (snapshot.pIIterator)
    {
        CSC_IIteratorUpdateIteration(snapshot.pIIterator);
    }

    return CSC_STATUS_SUCCESS;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayDestroy(_Inout_ CSC_DynamicArray* CONST pThis)
{
    CSC_STATUS status = CSC_DynamicArrayErase(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (pThis->pIIterator)
    {
        CSC_IIteratorOnDestruction(pThis->pIIterator);
    }

    return CSC_DynamicArrayZeroMemory(pThis);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayErase(_Inout_ CSC_DynamicArray* CONST pThis)
{
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (pThis->pData)
    {
        if (!CSC_IAllocatorIsUsable(pThis->pIAllocator))
        {
            return CSC_STATUS_GENERAL_FAILURE;
        }

        status = CSC_DynamicArrayClear(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        CSC_IAllocatorFree(pThis->pIAllocator, pThis->pData, pThis->reservedSpace);
        pThis->reservedSpace = (CSC_SIZE_T)0;
        pThis->pData = (CSC_PVOID)NULL;
    }

    return CSC_STATUS_SUCCESS;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayClear(_Inout_ CSC_DynamicArray* CONST pThis)
{
    CSC_SIZE_T iterator;
    CSC_DynamicArray snapshot;
    CSC_IContainer* pIteratorIContainer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    snapshot = *pThis;

    if (snapshot.elementCount && snapshot.pNestedContainerVTable)
    {
        for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
        {
            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
            snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
        }
    }

    pThis->elementCount = (CSC_SIZE_T)0;

    if (snapshot.pIIterator)
    {
        CSC_IIteratorInvalidateIteration(snapshot.pIIterator);
    }

    return CSC_STATUS_SUCCESS;
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayZeroMemory(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_DynamicArray* CONST pThis)
{
    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pThis->baseInterface.pIBaseInterfaceVirtualTable = (CONST CSC_IBaseInterfaceVirtualTable*)NULL;
    pThis->containerInterface.pIContainerVirtualTable = (CONST CSC_IContainerVirtualTable*)NULL;
    pThis->iterableInterface.pIIterableVirtualTable = (CONST CSC_IIterableVirtualTable*)NULL;

    pThis->elementSize = (CSC_SIZE_T)0;
    pThis->elementCount = (CSC_SIZE_T)0;
    pThis->reservedSpace = (CSC_SIZE_T)0;
    pThis->pData = (CSC_PVOID)NULL;

    pThis->pIIterator = (CSC_IIterator*)NULL;
    pThis->pIAllocator = (CONST CSC_IAllocator*)NULL;

    pThis->pNestedContainerVTable = (CONST CSC_IContainerVirtualTable*)NULL;

    return CSC_STATUS_SUCCESS;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayPushElement(_Inout_ CSC_DynamicArray* CONST pThis, _In_opt_ CONST CSC_PCVOID pValue)
{
    return CSC_DynamicArrayInsertRange(pThis, pThis->elementCount, (CSC_SIZE_T)1, pValue);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayPushFront(_Inout_ CSC_DynamicArray* CONST pThis, _In_opt_ CONST CSC_PCVOID pValue)
{
    return CSC_DynamicArrayInsertRange(pThis, (CSC_SIZE_T)0, (CSC_SIZE_T)1, pValue);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayPopElement(_Inout_ CSC_DynamicArray* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_opt_) CONST CSC_PVOID pValue)
{
    return CSC_DynamicArrayPopImpl(pThis, pValue, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayLazyPopElement(_Inout_ CSC_DynamicArray* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_opt_) CONST CSC_PVOID pValue)
{
    return CSC_DynamicArrayPopImpl(pThis, pValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayPopFront(_Inout_ CSC_DynamicArray* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_opt_) CONST CSC_PVOID pValue)
{
    return CSC_DynamicArrayPopImpl(pThis, pValue, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)TRUE);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayLazyPopFront(_Inout_ CSC_DynamicArray* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_opt_) CONST CSC_PVOID pValue)
{
    return CSC_DynamicArrayPopImpl(pThis, pValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayPopImpl(_Inout_ CSC_DynamicArray* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_opt_) CONST CSC_PVOID pValue, _In_ CONST CSC_BOOLEAN shrink, _In_ CONST CSC_BOOLEAN front)
{
    CSC_SIZE_T reserveSpaceBuffer, removeIndex;
    CSC_DynamicArray arrayBuffer;
    CSC_PVOID pElement, pBuffer;
    CSC_IContainer* pOutputIContainer;
    CONST CSC_IContainer* pElementIContainer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS || !pThis->elementCount)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    removeIndex = ((front) ? (CSC_SIZE_T)0 : pThis->elementCount - (CSC_SIZE_T)1);

    if (pValue)
    {
        pElement = ((front) ? CSC_DynamicArrayFront(pThis) : CSC_DynamicArrayBack(pThis));

        if (!pElement)
        {
            CSC_MemoryUtilsSetZeroMemory(pValue, pThis->elementSize);
            return CSC_STATUS_INVALID_PARAMETER;
        }

        if (pThis->pNestedContainerVTable)
        {
            CSC_MemoryUtilsSetZeroMemory(pValue, pThis->elementSize);

            if (front)
            {
                pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pElement, csc_bit_IContainer);
                status = pThis->pNestedContainerVTable->pInitialize(pValue, pThis->pNestedContainerVTable->pGetElementSize(pElementIContainer), pThis->pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    return status;
                }

                pOutputIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pValue, csc_bit_IContainer);
                status = pThis->pNestedContainerVTable->pCopy(pOutputIContainer, pElementIContainer);

                if (status != CSC_STATUS_SUCCESS)
                {
                    pThis->pNestedContainerVTable->pDestroy(pOutputIContainer);
                    return status;
                }

                CSC_DynamicArrayZeroMemory(&arrayBuffer);
                status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)FALSE);

                if (status != CSC_STATUS_SUCCESS)
                {
                    pThis->pNestedContainerVTable->pDestroy(pOutputIContainer);
                    return status;
                }

                status = CSC_DynamicArrayRemoveRangeImpl(&arrayBuffer, removeIndex, (CSC_SIZE_T)1, shrink);

                if (status != CSC_STATUS_SUCCESS)
                {
                    CSC_DynamicArrayDestroy(&arrayBuffer);
                    pThis->pNestedContainerVTable->pDestroy(pOutputIContainer);
                    return status;
                }

                pBuffer = pThis->pData;
                reserveSpaceBuffer = pThis->reservedSpace;

                pThis->pData = arrayBuffer.pData;
                pThis->reservedSpace = arrayBuffer.reservedSpace;
                --pThis->elementCount;

                arrayBuffer.pData = pBuffer;
                arrayBuffer.reservedSpace = reserveSpaceBuffer;
                ++arrayBuffer.elementCount;

                CSC_DynamicArrayDestroy(&arrayBuffer);

                if (pThis->pIIterator)
                {
                    CSC_IIteratorOnRemoval(pThis->pIIterator, removeIndex, (CSC_SIZE_T)1, pThis->elementCount);
                }

                return CSC_STATUS_SUCCESS;
            }
            else
            {
                pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pElement, csc_bit_IContainer);
                status = pThis->pNestedContainerVTable->pInitialize(pValue, pThis->pNestedContainerVTable->pGetElementSize(pElementIContainer), pThis->pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    return status;
                }

                pOutputIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pValue, csc_bit_IContainer);
                status = pThis->pNestedContainerVTable->pCopy(pOutputIContainer, pElementIContainer);

                if (status != CSC_STATUS_SUCCESS)
                {
                    pThis->pNestedContainerVTable->pDestroy(pOutputIContainer);
                    return status;
                }

                status = CSC_DynamicArrayRemoveRangeImpl(pThis, removeIndex, (CSC_SIZE_T)1, shrink);

                if (status != CSC_STATUS_SUCCESS)
                {
                    pThis->pNestedContainerVTable->pDestroy(pOutputIContainer);
                }

                return status;
            }
        }
        else
        {
            status = CSC_MemoryUtilsCopyMemory(pValue, (CSC_PCVOID)pElement, pThis->elementSize);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_MemoryUtilsSetZeroMemory(pValue, pThis->elementSize);
                return status;
            }

            status = CSC_DynamicArrayRemoveRangeImpl(pThis, removeIndex, (CSC_SIZE_T)1, shrink);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_MemoryUtilsSetZeroMemory(pValue, pThis->elementSize);
            }

            return status;
        }
    }
    else
    {
        return ((shrink) ? CSC_DynamicArrayRemoveRange(pThis, removeIndex, (CSC_SIZE_T)1) : CSC_DynamicArrayLazyRemoveRange(pThis, removeIndex, (CSC_SIZE_T)1));
    }
}


CSC_PVOID CSCMETHOD CSC_DynamicArrayAccessElement(_In_ CONST CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T index)
{
    if (CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS || !pThis->reservedSpace || index >= pThis->elementCount)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)((CSC_BYTE* CONST)pThis->pData + pThis->elementSize * index);
    }
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayFill(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pValue)
{
    CSC_PVOID pOldData;
    CSC_SIZE_T oldSize, oldReserve;
    CSC_DynamicArray arrayBuffer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_DynamicArrayErase(pThis);
    }

    CSC_DynamicArrayZeroMemory(&arrayBuffer);
    status = CSC_DynamicArrayInitialize(&arrayBuffer, pThis->elementSize, pThis->pIAllocator, pThis->pNestedContainerVTable);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayFillImpl(&arrayBuffer, numOfElements, pValue);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(&arrayBuffer);
        return status;
    }

    oldSize = pThis->elementCount;
    oldReserve = pThis->reservedSpace;
    pOldData = pThis->pData;

    pThis->elementCount = arrayBuffer.elementCount;
    pThis->reservedSpace = arrayBuffer.reservedSpace;
    pThis->pData = arrayBuffer.pData;

    arrayBuffer.elementCount = oldSize;
    arrayBuffer.reservedSpace = oldReserve;
    arrayBuffer.pData = pOldData;

    CSC_DynamicArrayDestroy(&arrayBuffer);

    if (pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return CSC_STATUS_SUCCESS;
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayFillImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pValue)
{
    CONST CSC_IContainer* pDefaultValueIContainer;
    CONST CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pNestedContainerVTable)
    {
        if (!pValue)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }

        pDefaultValueIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pValue, csc_bit_IContainer);

        if (!pDefaultValueIContainer || pDefaultValueIContainer->pIContainerVirtualTable != pThis->pNestedContainerVTable)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
    }

    if (pThis->elementCount)
    {
        CSC_DynamicArrayClear(pThis);
    }

    return CSC_DynamicArrayResizeImpl(pThis, numOfElements, pValue, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayFillRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pValue)
{
    CSC_PVOID pOldData;
    CSC_DynamicArray arrayBuffer;
    CSC_SIZE_T iterator, oldReserve;
    CSC_IContainer* pIteratorIContainer;
    CONST CSC_IContainer* pDefaultValueIContainer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (firstIndex >= pThis->elementCount || numOfElements > pThis->elementCount - firstIndex || (numOfElements && pThis->pNestedContainerVTable && !pValue))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (pThis->pNestedContainerVTable)
    {
        pDefaultValueIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pValue, csc_bit_IContainer);

        if (!pDefaultValueIContainer || pDefaultValueIContainer->pIContainerVirtualTable != pThis->pNestedContainerVTable)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        for (iterator = firstIndex; iterator < firstIndex + numOfElements; ++iterator)
        {
            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)arrayBuffer.pData + arrayBuffer.elementSize * iterator), csc_bit_IContainer);
            status = arrayBuffer.pNestedContainerVTable->pCopy(pIteratorIContainer, pDefaultValueIContainer);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_DynamicArrayDestroy(&arrayBuffer);
                return status;
            }
        }

        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pThis->pIIterator);
        }
    }
    else
    {
        if (pValue)
        {
            if (pThis->elementSize == (CSC_SIZE_T)1)
            {
                status = CSC_MemoryUtilsSetMemory((CSC_PVOID)((CSC_BYTE* CONST)pThis->pData + firstIndex), *(CONST CSC_BYTE* CONST)pValue, numOfElements);
            }
            else
            {
                status = CSC_MemoryUtilsSetArrayValue((CSC_PVOID)((CSC_BYTE* CONST)pThis->pData + pThis->elementSize * firstIndex), pValue, pThis->elementSize, numOfElements);
            }
        }
        else
        {
            status = CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)pThis->pData + pThis->elementSize * firstIndex), pThis->elementSize * numOfElements);
        }
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayReplaceRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements)
{
    CSC_PVOID pOldData;
    CSC_DynamicArray arrayBuffer;
    CSC_SIZE_T iterator, oldReserve;
    CSC_IContainer* pIteratorIContainer;
    CONST CSC_IContainer* pElementIContainer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (firstIndex >= pThis->elementCount || numOfElements > pThis->elementCount - firstIndex || (numOfElements && pThis->pNestedContainerVTable && !pElements))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (pThis->pNestedContainerVTable)
    {
        for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
        {
            pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + pThis->elementSize * iterator), csc_bit_IContainer);

            if (!pElementIContainer || pElementIContainer->pIContainerVirtualTable != pThis->pNestedContainerVTable)
            {
                return CSC_STATUS_INVALID_PARAMETER;
            }
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
        {
            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)arrayBuffer.pData + arrayBuffer.elementSize * (firstIndex + iterator)), csc_bit_IContainer);
            pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + pThis->elementSize * iterator), csc_bit_IContainer);
            status = arrayBuffer.pNestedContainerVTable->pCopy(pIteratorIContainer, pElementIContainer);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_DynamicArrayDestroy(&arrayBuffer);
                return status;
            }
        }

        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pThis->pIIterator);
        }
    }
    else
    {
        if (pElements)
        {
            status = CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)pThis->pData + pThis->elementSize * firstIndex), pElements, pThis->elementSize * numOfElements);
        }
        else
        {
            status = CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)pThis->pData + pThis->elementSize * firstIndex), pThis->elementSize * numOfElements);
        }
    }

    return status;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayCopy(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_DynamicArray* CONST pSrc)
{
    CSC_STATUS status = CSC_DynamicArrayIsValid(pSrc);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        if (pThis == pSrc)
        {
            return CSC_STATUS_SUCCESS;
        }

        if (pSrc->elementCount)
        {
            return CSC_DynamicArrayCopyArray(pThis, pSrc->elementSize, pSrc->elementCount, pSrc->pData, pSrc->pNestedContainerVTable);
        }
        else
        {
            status = CSC_DynamicArrayErase(pThis);

            if (status != CSC_STATUS_SUCCESS)
            {
                return status;
            }

            pThis->elementSize = pSrc->elementSize;
            pThis->pNestedContainerVTable = pSrc->pNestedContainerVTable;

            return CSC_STATUS_SUCCESS;
        }
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayMove(_Inout_ CSC_DynamicArray* CONST pThis, _Inout_ CSC_DynamicArray* CONST pSrc)
{
    CSC_STATUS status;

    if (CSC_DynamicArrayIsValid(pSrc) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis == pSrc)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pIAllocator == pSrc->pIAllocator)
    {
        status = CSC_DynamicArrayErase(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        pThis->elementSize = pSrc->elementSize;
        pThis->pNestedContainerVTable = pSrc->pNestedContainerVTable;
        pThis->elementCount = pSrc->elementCount;
        pThis->reservedSpace = pSrc->reservedSpace;
        pThis->pData = pSrc->pData;

        pSrc->elementCount = (CSC_SIZE_T)0;
        pSrc->reservedSpace = (CSC_SIZE_T)0;
        pSrc->pData = (CSC_PVOID)NULL;

        if (pSrc->pIIterator)
        {
            CSC_IIteratorInvalidateIteration(pSrc->pIIterator);
        }
    }
    else
    {
        if (pSrc->elementCount)
        {
            status = CSC_DynamicArrayCopyArray(pThis, pSrc->elementSize, pSrc->elementCount, pSrc->pData, pSrc->pNestedContainerVTable);

            if (status != CSC_STATUS_SUCCESS)
            {
                return status;
            }
        }
        else
        {
            status = CSC_DynamicArrayErase(pThis);

            if (status != CSC_STATUS_SUCCESS)
            {
                return status;
            }

            pThis->elementSize = pSrc->elementSize;
            pThis->pNestedContainerVTable = pSrc->pNestedContainerVTable;
        }

        CSC_DynamicArrayErase(pSrc);
    }

    return CSC_STATUS_SUCCESS;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayCopyArray(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements, _In_opt_ CONST CSC_IContainerVirtualTable* CONST pNestedContainerVTable)
{
    CSC_PVOID pBuffer;
    CSC_SIZE_T oldReserve;
    CSC_DynamicArray arrayBuffer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!elementSize || elementSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        status = CSC_DynamicArrayErase(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        pThis->elementSize = elementSize;
        pThis->pNestedContainerVTable = pNestedContainerVTable;

        return CSC_STATUS_SUCCESS;
    }
    else if ((pNestedContainerVTable && !pElements) || numOfElements > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / elementSize)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!pNestedContainerVTable && pThis->reservedSpace >= elementSize * numOfElements)
    {
        CSC_DynamicArrayClear(pThis);

        pThis->elementSize = elementSize;
        pThis->elementCount = numOfElements;
        pThis->pNestedContainerVTable = (CONST CSC_IContainerVirtualTable*)NULL;

        if (pElements)
        {
            CSC_MemoryUtilsCopyMemory(pThis->pData, pElements, elementSize * numOfElements);
        }
        else
        {
            CSC_MemoryUtilsSetZeroMemory(pThis->pData, elementSize * numOfElements);
        }
    }
    else
    {
        CSC_DynamicArrayZeroMemory(&arrayBuffer);

        if (!pNestedContainerVTable && !pElements)
        {
            status = CSC_DynamicArrayInitialize(&arrayBuffer, elementSize, pThis->pIAllocator, (CONST CSC_IContainerVirtualTable* CONST)NULL);

            if (status != CSC_STATUS_SUCCESS)
            {
                return status;
            }

            status = CSC_DynamicArrayResizeImpl(&arrayBuffer, numOfElements, (CONST CSC_PCVOID)NULL, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_DynamicArrayDestroy(&arrayBuffer);
            }
        }
        else
        {
            status = CSC_DynamicArrayInitializeArrayImpl(&arrayBuffer, elementSize, numOfElements, pElements, pThis->pIAllocator, pNestedContainerVTable, (CSC_BOOLEAN)FALSE);
        }

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        oldReserve = arrayBuffer.reservedSpace;
        pBuffer = arrayBuffer.pData;
        
        arrayBuffer.elementSize = pThis->elementSize;
        arrayBuffer.elementCount = pThis->elementCount;
        arrayBuffer.reservedSpace = pThis->reservedSpace;
        arrayBuffer.pData = pThis->pData;
        arrayBuffer.pNestedContainerVTable = pThis->pNestedContainerVTable;

        pThis->elementSize = elementSize;
        pThis->elementCount = numOfElements;
        pThis->reservedSpace = oldReserve;
        pThis->pData = pBuffer;
        pThis->pNestedContainerVTable = pNestedContainerVTable;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            CSC_IIteratorInvalidateIteration(pThis->pIIterator);
        }
    }

    return CSC_STATUS_SUCCESS;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayInsertElement(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_opt_ CONST CSC_PCVOID pValue)
{
    return CSC_DynamicArrayInsertRange(pThis, insertIndex, (CSC_SIZE_T)1, pValue);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayInsertRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements)
{
    CSC_PVOID pOldData;
    CSC_SIZE_T oldSize, oldReserve;
    CSC_DynamicArray arrayBuffer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (insertIndex > pThis->elementCount || numOfElements > (CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / pThis->elementSize) - pThis->elementCount || (numOfElements && pThis->pNestedContainerVTable && !pElements))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (insertIndex == pThis->elementCount)
    {
        return CSC_DynamicArrayInsertRangeImpl(pThis, insertIndex, numOfElements, pElements, (CSC_BOOLEAN)TRUE);
    }

    CSC_DynamicArrayZeroMemory(&arrayBuffer);
    status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayInsertRangeImpl(&arrayBuffer, insertIndex, numOfElements, pElements, (CSC_BOOLEAN)TRUE);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(&arrayBuffer);
        return status;
    }

    oldSize = pThis->elementCount;
    oldReserve = pThis->reservedSpace;
    pOldData = pThis->pData;

    pThis->elementCount = arrayBuffer.elementCount;
    pThis->reservedSpace = arrayBuffer.reservedSpace;
    pThis->pData = arrayBuffer.pData;

    arrayBuffer.elementCount = oldSize;
    arrayBuffer.reservedSpace = oldReserve;
    arrayBuffer.pData = pOldData;

    CSC_DynamicArrayDestroy(&arrayBuffer);

    if (pThis->pIIterator)
    {
        CSC_IIteratorOnInsertion(pThis->pIIterator, insertIndex, numOfElements, pThis->elementCount);
    }

    return CSC_STATUS_SUCCESS;
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayInsertCopy(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_DynamicArray* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_DynamicArrayIsValid(pSrc);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        return ((pSrc->elementCount) ? CSC_DynamicArrayInsertRange(pThis, insertIndex, pSrc->elementCount, pSrc->pData) : CSC_STATUS_SUCCESS);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayInsertMove(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _Inout_ CSC_DynamicArray* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_DynamicArrayInsertCopy(pThis, insertIndex, pSrc);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (pThis == pSrc)
    {
        return CSC_STATUS_SUCCESS;
    }
    else
    {
        CSC_DynamicArrayErase(pSrc);
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayAppendRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements)
{
    CONST CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        return CSC_DynamicArrayInsertRange(pThis, pThis->elementCount, numOfElements, pElements);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayAppendCopy(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_DynamicArray* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        return CSC_DynamicArrayInsertCopy(pThis, pThis->elementCount, pSrc);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayAppendMove(_Inout_ CSC_DynamicArray* CONST pThis, _Inout_ CSC_DynamicArray* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_DynamicArrayAppendCopy(pThis, pSrc);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (pThis == pSrc)
    {
        return CSC_STATUS_SUCCESS;
    }
    else
    {
        CSC_DynamicArrayErase(pSrc);
        return CSC_STATUS_SUCCESS;
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayPrependRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements)
{
    return CSC_DynamicArrayInsertRange(pThis, (CSC_SIZE_T)0, numOfElements, pElements);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayPrependCopy(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_DynamicArray* CONST pSrc)
{
    return CSC_DynamicArrayInsertCopy(pThis, (CSC_SIZE_T)0, pSrc);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayPrependMove(_Inout_ CSC_DynamicArray* CONST pThis, _Inout_ CSC_DynamicArray* CONST pSrc)
{
    return CSC_DynamicArrayInsertMove(pThis, (CSC_SIZE_T)0, pSrc);
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayInsertRangeImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements, _In_ CONST CSC_BOOLEAN useInitReserve)
{
    CSC_PVOID pNewData;
    CSC_DynamicArray snapshot;
    CSC_SIZE_T allocationSize, iterator;
    CSC_IContainer* pIteratorIContainer;
    CSC_IContainer* pIteratorIContainerSrc;
    CONST CSC_IContainer* pElementIContainer;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    snapshot = *pThis;

    if (insertIndex > snapshot.elementCount || numOfElements > (CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / snapshot.elementSize) - snapshot.elementCount || (numOfElements && snapshot.pNestedContainerVTable && !pElements))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (!snapshot.elementCount && useInitReserve)
    {
        allocationSize = CSC_DynamicArrayCalculateAllocReserve(snapshot.elementSize, numOfElements);
    }
    else
    {
        if (numOfElements == (CSC_SIZE_T)1)
        {
            allocationSize = CSC_DynamicArrayCalculatePushSize(pThis);
        }
        else
        {
            allocationSize = CSC_DynamicArrayCalculateRequestResize(pThis, snapshot.elementCount + numOfElements, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
        }
    }

    if (allocationSize == CSC_DYNAMIC_ARRAY_CALCULATION_ERROR)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (snapshot.pNestedContainerVTable)
    {
        for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
        {
            pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + snapshot.elementSize * iterator), csc_bit_IContainer);

            if (!pElementIContainer || pElementIContainer->pIContainerVirtualTable != snapshot.pNestedContainerVTable)
            {
                return CSC_STATUS_INVALID_PARAMETER;
            }
        }
    }

    if (allocationSize <= snapshot.reservedSpace)
    {
        if (snapshot.pNestedContainerVTable)
        {
            CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * snapshot.elementCount), snapshot.elementSize * numOfElements);

            for (iterator = snapshot.elementCount; iterator < snapshot.elementCount + numOfElements; ++iterator)
            {
                pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + snapshot.elementSize * (iterator - snapshot.elementCount)), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pElementIContainer), snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    --iterator;
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                while (iterator >= snapshot.elementCount && iterator < snapshot.elementCount + numOfElements)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (iterator == snapshot.elementCount)
                    {
                        break;
                    }

                    --iterator;
                }

                return status;
            }

            for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount - insertIndex; ++iterator)
            {
                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * ((snapshot.elementCount + numOfElements) - iterator - (CSC_SIZE_T)1)), csc_bit_IContainer);
                pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (snapshot.elementCount - iterator - (CSC_SIZE_T)1)), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pMove(pIteratorIContainer, pIteratorIContainerSrc);

                if (status != CSC_STATUS_SUCCESS)
                {
                    --iterator;
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                while (iterator >= (CSC_SIZE_T)0 && iterator < snapshot.elementCount - insertIndex)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * ((snapshot.elementCount) - iterator - (CSC_SIZE_T)1)), csc_bit_IContainer);
                    pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * ((snapshot.elementCount + numOfElements) - iterator - (CSC_SIZE_T)1)), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pMove(pIteratorIContainer, pIteratorIContainerSrc);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                for (iterator = snapshot.elementCount; iterator < snapshot.elementCount + numOfElements; ++iterator)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
                }

                return status;
            }

            for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
            {
                pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + snapshot.elementSize * iterator), csc_bit_IContainer);
                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (insertIndex + iterator)), csc_bit_IContainer);

                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, pElementIContainer);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount - insertIndex; ++iterator)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (insertIndex + iterator)), csc_bit_IContainer);
                    pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (insertIndex + numOfElements + iterator)), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pMove(pIteratorIContainer, pIteratorIContainerSrc);
                }

                for (iterator = snapshot.elementCount; iterator < snapshot.elementCount + numOfElements; ++iterator)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
                }

                return status;
            }
        }
        else
        {
            if (insertIndex < snapshot.elementCount)
            {
                status = CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (insertIndex + numOfElements)), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), snapshot.elementSize * (snapshot.elementCount - insertIndex));

                if (status != CSC_STATUS_SUCCESS)
                {
                    return status;
                }

                status = (pElements) ? CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), pElements, snapshot.elementSize * numOfElements) : CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), snapshot.elementSize * numOfElements);

                if (status != CSC_STATUS_SUCCESS)
                {
                    CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (insertIndex + numOfElements)), snapshot.elementSize* (snapshot.elementCount - insertIndex));
                }
            }
            else
            {
                status = (pElements) ? CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), pElements, snapshot.elementSize * numOfElements) : CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), snapshot.elementSize * numOfElements);
            }
        }

        if (status == CSC_STATUS_SUCCESS)
        {
            pThis->elementCount += numOfElements;

            if (snapshot.pIIterator)
            {
                CSC_IIteratorOnInsertion(snapshot.pIIterator, insertIndex, numOfElements, pThis->elementCount);
            }
        }

        return status;
    }

    if (!CSC_IAllocatorIsUsable(snapshot.pIAllocator))
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }

    pNewData = CSC_IAllocatorAlloc(snapshot.pIAllocator, allocationSize);

    if (!pNewData)
    {
        return CSC_STATUS_MEMORY_NOT_ALLOCATED;
    }

    if (snapshot.pData)
    {
        if (snapshot.pNestedContainerVTable)
        {
            CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * (snapshot.elementCount + numOfElements));

            for (iterator = (CSC_SIZE_T)0; iterator < insertIndex; ++iterator)
            {
                pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    --iterator;
                    break;
                }

                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                while (iterator >= (CSC_SIZE_T)0 && iterator < insertIndex)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface * CONST)((CONST CSC_BYTE * CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }

            for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
            {
                pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * (insertIndex + iterator)), snapshot.pNestedContainerVTable->pGetElementSize(pElementIContainer), snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    if (!iterator)
                    {
                        iterator = CSC_CONTAINER_INVALID_INDEX;
                    }
                    else
                    {
                        --iterator;
                    }
                    break;
                }

                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * (insertIndex + iterator)), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, pElementIContainer);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                if (iterator == CSC_CONTAINER_INVALID_INDEX)
                {
                    iterator = (insertIndex) ? insertIndex - (CSC_SIZE_T)1 : CSC_CONTAINER_INVALID_INDEX;
                }
                else
                {
                    iterator += insertIndex;
                }
                
                while (iterator >= (CSC_SIZE_T)0 && iterator < insertIndex + numOfElements)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }

            if (insertIndex < snapshot.elementCount)
            {
                for (iterator = insertIndex; iterator < snapshot.elementCount; ++iterator)
                {
                    pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * (iterator + numOfElements)), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        if (!iterator)
                        {
                            iterator = CSC_CONTAINER_INVALID_INDEX;
                        }
                        else
                        {
                            --iterator;
                        }
                        break;
                    }

                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * (iterator + numOfElements)), csc_bit_IContainer);
                    status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        break;
                    }
                }

                if (status != CSC_STATUS_SUCCESS)
                {
                    if (iterator == CSC_CONTAINER_INVALID_INDEX)
                    {
                        iterator = insertIndex + numOfElements - (CSC_SIZE_T)1;
                    }
                    else
                    {
                        iterator += numOfElements;
                    }

                    while (iterator >= (CSC_SIZE_T)0 && iterator < snapshot.elementCount + numOfElements)
                    {
                        pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                        snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                        if (!iterator)
                        {
                            break;
                        }

                        --iterator;
                    }

                    CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                    return status;
                }
            }

            for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
            {
                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
            }
        }
        else
        {
            status = CSC_MemoryUtilsCopyMemory(pNewData, (CSC_PCVOID)snapshot.pData, snapshot.elementSize * insertIndex);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }

            if (insertIndex < snapshot.elementCount)
            {
                status = CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * (insertIndex + numOfElements)), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * insertIndex), snapshot.elementSize * (snapshot.elementCount - insertIndex));

                if (status != CSC_STATUS_SUCCESS)
                {
                    CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                    return status;
                }
            }

            if (pElements)
            {
                status = CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * insertIndex), pElements, snapshot.elementSize * numOfElements);
            }
            else
            {
                status = CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * insertIndex), snapshot.elementSize * numOfElements);
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }

        CSC_IAllocatorFree(snapshot.pIAllocator, snapshot.pData, snapshot.reservedSpace);
    }
    else
    {
        if (snapshot.pNestedContainerVTable)
        {
            CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * numOfElements);

            for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
            {
                pElementIContainer = (CONST CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pElements + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pElementIContainer), snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    --iterator;
                    break;
                }

                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, pElementIContainer);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                while (iterator >= (CSC_SIZE_T)0 && iterator < numOfElements)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }
        else
        {
            if (pElements)
            {
                status = CSC_MemoryUtilsCopyMemory(pNewData, pElements, snapshot.elementSize * numOfElements);
            }
            else
            {
                status = CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * numOfElements);
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }
    }

    pThis->pData = pNewData;
    pThis->reservedSpace = allocationSize;
    pThis->elementCount += numOfElements;

    if (snapshot.pIIterator)
    {
        CSC_IIteratorOnInsertion(snapshot.pIIterator, insertIndex, numOfElements, pThis->elementCount);
    }

    return CSC_STATUS_SUCCESS;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayRemoveElement(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex)
{
    return CSC_DynamicArrayRemoveRange(pThis, removeIndex, (CSC_SIZE_T)1);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayLazyRemoveElement(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex)
{
    return CSC_DynamicArrayLazyRemoveRange(pThis, removeIndex, (CSC_SIZE_T)1);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayRemoveRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements)
{
    return CSC_DynamicArrayRemoveImpl(pThis, removeIndex, numOfElements, (CSC_BOOLEAN)TRUE);
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayLazyRemoveRange(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements)
{
    return CSC_DynamicArrayRemoveImpl(pThis, removeIndex, numOfElements, (CSC_BOOLEAN)FALSE);
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayRemoveImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_BOOLEAN shrink)
{
    CSC_PVOID pOldData;
    CSC_SIZE_T oldSize, oldReserve;
    CSC_DynamicArray arrayBuffer;
    CSC_STATUS status;

    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pThis->pNestedContainerVTable)
    {
        status = CSC_DynamicArrayIsValid(pThis);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        if (removeIndex >= pThis->elementCount || numOfElements > pThis->elementCount - removeIndex)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }

        if (!numOfElements)
        {
            return (shrink) ? CSC_DynamicArrayShrinkToFit(pThis) : CSC_STATUS_SUCCESS;
        }

        if (removeIndex + numOfElements == pThis->elementCount)
        {
            return CSC_DynamicArrayRemoveRangeImpl(pThis, removeIndex, numOfElements, shrink);
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pThis, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        status = CSC_DynamicArrayRemoveRangeImpl(&arrayBuffer, removeIndex, numOfElements, shrink);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        oldSize = pThis->elementCount;
        oldReserve = pThis->reservedSpace;
        pOldData = pThis->pData;

        pThis->elementCount = arrayBuffer.elementCount;
        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.elementCount = oldSize;
        arrayBuffer.reservedSpace = oldReserve;
        arrayBuffer.pData = pOldData;

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (pThis->pIIterator)
        {
            CSC_IIteratorOnRemoval(pThis->pIIterator, removeIndex, numOfElements, pThis->elementCount);
        }

        return CSC_STATUS_SUCCESS;
    }
    else
    {
        return CSC_DynamicArrayRemoveRangeImpl(pThis, removeIndex, numOfElements, shrink);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayRemoveRangeImpl(_Inout_ CSC_DynamicArray* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_BOOLEAN shrink)
{
    CSC_PVOID pNewData;
    CSC_DynamicArray snapshot;
    CSC_SIZE_T allocationSize, iterator;
    CSC_IContainer* pIteratorIContainer;
    CSC_IContainer* pIteratorIContainerSrc;
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    snapshot = *pThis;

    if (removeIndex >= snapshot.elementCount || numOfElements > snapshot.elementCount - removeIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return (shrink) ? CSC_DynamicArrayShrinkToFit(pThis) : CSC_STATUS_SUCCESS;
    }

    if (numOfElements == snapshot.elementCount)
    {
        if (shrink)
        {
            if (!CSC_IAllocatorIsUsable(snapshot.pIAllocator))
            {
                return CSC_STATUS_GENERAL_FAILURE;
            }

            return CSC_DynamicArrayErase(pThis);
        }
        else
        {
            return CSC_DynamicArrayClear(pThis);
        }
    }

    allocationSize = CSC_DYNAMIC_ARRAY_CALCULATION_ERROR;

    if (shrink)
    {
        if (numOfElements == (CSC_SIZE_T)1)
        {
            allocationSize = CSC_DynamicArrayCalculatePopSize(pThis);
        }
        else
        {
            allocationSize = CSC_DynamicArrayCalculateRequestResize(pThis, snapshot.elementCount - numOfElements, (CSC_BOOLEAN)FALSE, shrink);
        }

        if (allocationSize == CSC_DYNAMIC_ARRAY_CALCULATION_ERROR)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
    }

    if (!shrink || allocationSize == snapshot.reservedSpace)
    {
        if (snapshot.pNestedContainerVTable)
        {
            if (removeIndex + numOfElements < snapshot.elementCount)
            {
                for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount - (removeIndex + numOfElements); ++iterator)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (removeIndex + iterator)), csc_bit_IContainer);
                    pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (removeIndex + numOfElements + iterator)), csc_bit_IContainer);

                    status = snapshot.pNestedContainerVTable->pMove(pIteratorIContainer, pIteratorIContainerSrc);

                    if (status != CSC_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }
            }

            for (iterator = snapshot.elementCount - numOfElements; iterator < snapshot.elementCount; ++iterator)
            {
                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
            }
        }
        else
        {
            if (removeIndex + numOfElements < snapshot.elementCount)
            {
                status = CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * removeIndex), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (removeIndex + numOfElements)), snapshot.elementSize * (snapshot.elementCount - (removeIndex + numOfElements)));

                if (status != CSC_STATUS_SUCCESS)
                {
                    return status;
                }
            }
        }

        pThis->elementCount -= numOfElements;

        if (snapshot.pIIterator)
        {
            CSC_IIteratorOnRemoval(snapshot.pIIterator, removeIndex, numOfElements, pThis->elementCount);
        }

        return CSC_STATUS_SUCCESS;
    }

    if (!CSC_IAllocatorIsUsable(snapshot.pIAllocator))
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }

    pNewData = CSC_IAllocatorAlloc(snapshot.pIAllocator, allocationSize);

    if (!pNewData)
    {
        return CSC_STATUS_MEMORY_NOT_ALLOCATED;
    }

    if (snapshot.pNestedContainerVTable)
    {
        CSC_MemoryUtilsSetZeroMemory(pNewData, snapshot.elementSize * (snapshot.elementCount - numOfElements));

        if (removeIndex)
        {
            for (iterator = (CSC_SIZE_T)0; iterator < removeIndex; ++iterator)
            {
                pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    --iterator;
                    break;
                }

                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                while (iterator >= (CSC_SIZE_T)0 && iterator < removeIndex)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }

        if (removeIndex + numOfElements < snapshot.elementCount)
        {
            for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount - (removeIndex + numOfElements); ++iterator)
            {
                pIteratorIContainerSrc = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (removeIndex + numOfElements + iterator)), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pInitialize((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * (removeIndex + iterator)), snapshot.pNestedContainerVTable->pGetElementSize(pIteratorIContainerSrc), snapshot.pIAllocator);

                if (status != CSC_STATUS_SUCCESS)
                {
                    if (!iterator)
                    {
                        iterator = CSC_CONTAINER_INVALID_INDEX;
                    }
                    else
                    {
                        --iterator;
                    }
                    break;
                }

                pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * (removeIndex + iterator)), csc_bit_IContainer);
                status = snapshot.pNestedContainerVTable->pCopy(pIteratorIContainer, (CONST CSC_IContainer*)pIteratorIContainerSrc);

                if (status != CSC_STATUS_SUCCESS)
                {
                    break;
                }
            }

            if (status != CSC_STATUS_SUCCESS)
            {
                if (iterator == CSC_CONTAINER_INVALID_INDEX)
                {
                    iterator = removeIndex - (CSC_SIZE_T)1;
                }
                else
                {
                    iterator += removeIndex;
                }

                while (iterator >= (CSC_SIZE_T)0 && iterator < snapshot.elementCount - numOfElements)
                {
                    pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)pNewData + snapshot.elementSize * iterator), csc_bit_IContainer);
                    snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);

                    if (!iterator)
                    {
                        break;
                    }

                    --iterator;
                }

                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }

        for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
        {
            pIteratorIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), csc_bit_IContainer);
            snapshot.pNestedContainerVTable->pDestroy(pIteratorIContainer);
        }
    }
    else
    {
        if (removeIndex)
        {
            status = CSC_MemoryUtilsCopyMemory(pNewData, (CSC_PCVOID)snapshot.pData, snapshot.elementSize * removeIndex);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }

        if (removeIndex + numOfElements < snapshot.elementCount)
        {
            status = CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)pNewData + snapshot.elementSize * removeIndex), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (removeIndex + numOfElements)), snapshot.elementSize * (snapshot.elementCount - (removeIndex + numOfElements)));

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_IAllocatorFree(snapshot.pIAllocator, pNewData, allocationSize);
                return status;
            }
        }
    }

    CSC_IAllocatorFree(snapshot.pIAllocator, snapshot.pData, snapshot.reservedSpace);

    pThis->pData = pNewData;
    pThis->reservedSpace = allocationSize;
    pThis->elementCount -= numOfElements;

    if (snapshot.pIIterator)
    {
        CSC_IIteratorOnRemoval(snapshot.pIIterator, removeIndex, numOfElements, pThis->elementCount);
    }

    return CSC_STATUS_SUCCESS;
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayReverse(_Inout_ CSC_DynamicArray* CONST pThis)
{
    CSC_PVOID pBuffer;
    CSC_SIZE_T iterator;
    CSC_DynamicArray snapshot;
    CSC_DynamicArray arrayBuffer;
    CSC_BYTE buffer[(CSC_SIZE_T)0x100];
    CSC_STATUS status = CSC_DynamicArrayIsValid(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    snapshot = *pThis;

    if (snapshot.elementCount <= (CSC_SIZE_T)1)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (snapshot.pNestedContainerVTable)
    {
        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitialize(&arrayBuffer, snapshot.elementSize, snapshot.pIAllocator, snapshot.pNestedContainerVTable);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        status = CSC_DynamicArrayResizeImpl(&arrayBuffer, snapshot.elementCount, (CSC_PCVOID)NULL, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount; ++iterator)
        {
            status = CSC_DynamicArrayInsertRangeImpl(&arrayBuffer, arrayBuffer.elementCount, (CSC_SIZE_T)1, (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (snapshot.elementCount - iterator - (CSC_SIZE_T)1)), (CSC_BOOLEAN)FALSE);

            if (status != CSC_STATUS_SUCCESS)
            {
                CSC_DynamicArrayDestroy(&arrayBuffer);
                return status;
            }
        }

        pThis->reservedSpace = arrayBuffer.reservedSpace;
        pThis->pData = arrayBuffer.pData;

        arrayBuffer.reservedSpace = snapshot.reservedSpace;
        arrayBuffer.pData = snapshot.pData;

        CSC_DynamicArrayDestroy(&arrayBuffer);
    }
    else
    {
        if (snapshot.elementSize > (CSC_SIZE_T)sizeof(buffer))
        {
            if (!CSC_IAllocatorIsUsable(snapshot.pIAllocator))
            {
                return CSC_STATUS_GENERAL_FAILURE;
            }

            pBuffer = CSC_IAllocatorAlloc(snapshot.pIAllocator, snapshot.elementSize);

            if (!pBuffer)
            {
                return CSC_STATUS_MEMORY_NOT_ALLOCATED;
            }

            for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount >> (CSC_SIZE_T)1; ++iterator)
            {
                CSC_MemoryUtilsCopyMemory(pBuffer, (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), snapshot.elementSize);
                CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (snapshot.elementCount - iterator - (CSC_SIZE_T)1)), snapshot.elementSize);
                CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (snapshot.elementCount - iterator - (CSC_SIZE_T)1)), (CSC_PCVOID)pBuffer, snapshot.elementSize);
            }

            CSC_IAllocatorFree(snapshot.pIAllocator, pBuffer, snapshot.elementSize);
        }
        else
        {
            for (iterator = (CSC_SIZE_T)0; iterator < snapshot.elementCount >> (CSC_SIZE_T)1; ++iterator)
            {
                CSC_MemoryUtilsCopyMemory((CSC_PVOID)buffer, (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), snapshot.elementSize);
                CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * iterator), (CSC_PCVOID)((CONST CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (snapshot.elementCount - iterator - (CSC_SIZE_T)1)), snapshot.elementSize);
                CSC_MemoryUtilsCopyMemory((CSC_PVOID)((CSC_BYTE* CONST)snapshot.pData + snapshot.elementSize * (snapshot.elementCount - iterator - (CSC_SIZE_T)1)), (CSC_PCVOID)buffer, snapshot.elementSize);
            }
        }
    }

    if (snapshot.pIIterator)
    {
        CSC_IIteratorInvalidateIteration(snapshot.pIIterator);
    }

    return CSC_STATUS_SUCCESS;
}


CSC_PVOID CSCMETHOD CSC_DynamicArrayFront(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return CSC_DynamicArrayAccessElement(pThis, (CSC_SIZE_T)0);
}

CSC_PVOID CSCMETHOD CSC_DynamicArrayBack(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    if (!pThis || !pThis->elementCount)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayAccessElement(pThis, pThis->elementCount - (CSC_SIZE_T)1);
    }
}

CSC_PVOID CSCMETHOD CSC_DynamicArrayData(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    if (CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return pThis->pData;
    }
}


CSC_STATUS CSCMETHOD CSC_DynamicArrayIsEmpty(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    if (CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return ((pThis->elementCount && pThis->pData && pThis->reservedSpace) ? CSC_STATUS_GENERAL_FAILURE : CSC_STATUS_SUCCESS);
    }
}

CSC_STATUS CSCMETHOD CSC_DynamicArrayIsValid(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return (!pThis || !pThis->elementSize || pThis->elementSize > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE || pThis->baseInterface.pIBaseInterfaceVirtualTable != &g_dynamicArrayVirtualTable.baseInterfaceVTable || pThis->containerInterface.pIContainerVirtualTable != &g_dynamicArrayVirtualTable.containerInterfaceVTable || pThis->iterableInterface.pIIterableVirtualTable != &g_dynamicArrayVirtualTable.iterableInterfaceVTable || !pThis->pIAllocator || (pThis->pData && !pThis->reservedSpace) || (pThis->reservedSpace && !pThis->pData) || pThis->elementCount > CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / pThis->elementSize || (pThis->elementCount * pThis->elementSize) > pThis->reservedSpace) ? CSC_STATUS_INVALID_PARAMETER : CSC_STATUS_SUCCESS;
}


CSC_SIZE_T CSCMETHOD CSC_DynamicArrayGetSize(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return ((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? CSC_CONTAINER_INVALID_LENGTH : pThis->elementCount);
}

CSC_SIZE_T CSCMETHOD CSC_DynamicArrayGetCapacity(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return ((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? CSC_CONTAINER_INVALID_LENGTH : ((pThis->reservedSpace) ? pThis->reservedSpace / pThis->elementSize : (CSC_SIZE_T)0));
}

CSC_SIZE_T CSCMETHOD CSC_DynamicArrayGetMaxElements(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return ((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? CSC_CONTAINER_INVALID_LENGTH : CSC_DYNAMIC_ARRAY_MAXIMUM_SPACE / pThis->elementSize);
}

CSC_SIZE_T CSCMETHOD CSC_DynamicArrayGetElementSize(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return ((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? (CSC_SIZE_T)0 : pThis->elementSize);
}

CSC_IBaseInterface* CSCMETHOD CSC_DynamicArrayGetIBaseInterface(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return (CSC_IBaseInterface*)((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : &pThis->baseInterface);
}

CSC_IContainer* CSCMETHOD CSC_DynamicArrayGetIContainer(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return (CSC_IContainer*)((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : &pThis->containerInterface);
}

CSC_IIterable* CSCMETHOD CSC_DynamicArrayGetIIterable(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return (CSC_IIterable*)((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : &pThis->iterableInterface);
}

CSC_IAllocator* CSCMETHOD CSC_DynamicArrayGetIAllocator(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return (CSC_IAllocator*)((CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? NULL : pThis->pIAllocator);
}

CONST CSC_IContainerVirtualTable* CSCMETHOD CSC_DynamicArrayGetNestedContainerVTable(_In_ CONST CSC_DynamicArray* CONST pThis)
{
    return (CSC_DynamicArrayIsValid(pThis) != CSC_STATUS_SUCCESS) ? (CONST CSC_IContainerVirtualTable*)NULL : pThis->pNestedContainerVTable;
}


static CSC_PCVOID CSCMETHOD CSC_DynamicArrayIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)pThis;

    if (CSC_DynamicArrayIsValid(pDynamicArray) != CSC_STATUS_SUCCESS)
    {
        return (CSC_PCVOID)NULL;
    }

    switch (interfaceType)
    {
        case csc_bit_IContainer:
        {
            return (CSC_PCVOID)&pDynamicArray->containerInterface;
        }

        case csc_bit_IIterable:
        {
            return (CSC_PCVOID)&pDynamicArray->iterableInterface;
        }

        default:
        {
            return (CSC_PCVOID)NULL;
        }
    }

    return (CSC_PCVOID)NULL;
}


static CSC_DynamicArray* CSCMETHOD CSC_DynamicArrayIContainerGetObjectPointer(_In_ CONST CSC_IContainer* CONST pThis)
{
    if (!pThis || pThis->pIContainerVirtualTable != &g_dynamicArrayVirtualTable.containerInterfaceVTable)
    {
        return (CSC_DynamicArray*)NULL;
    }
    else
    {
        return (CSC_DynamicArray*)((CONST CSC_BYTE* CONST)pThis - CSC_OFFSETOF(CSC_DynamicArray, containerInterface));
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerInitialize(_Inout_ CONST CSC_PVOID pMemoryBaseAddress, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    if (!pMemoryBaseAddress || !elementSize || !pIAllocator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayInitialize((CSC_DynamicArray* CONST)pMemoryBaseAddress, elementSize, pIAllocator, (CONST CSC_IContainerVirtualTable* CONST)NULL);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerErase(_Inout_ CSC_IContainer* CONST pThis)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayErase(pDynamicArray);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerDestroy(_Inout_ CSC_IContainer* CONST pThis)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayDestroy(pDynamicArray);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerCopy(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_IContainer* CONST pSrc)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);
    CONST CSC_DynamicArray* CONST pSrcDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pSrc);

    if (!pDynamicArray || !pSrcDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayCopy(pDynamicArray, pSrcDynamicArray);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerMove(_Inout_ CSC_IContainer* CONST pThis, _Inout_ CSC_IContainer* CONST pSrc)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);
    CSC_DynamicArray* CONST pSrcDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pSrc);

    if (!pDynamicArray || !pSrcDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayMove(pDynamicArray, pSrcDynamicArray);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerInsertRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayInsertRange(pDynamicArray, insertIndex, numOfElements, pElements);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerRemoveRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayRemoveRange(pDynamicArray, removeIndex, numOfElements);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerSwapValues(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T secondIndex)
{
    CSC_STATUS status;
    CSC_SIZE_T oldReserve;
    CSC_IContainer* pFirstIContainer;
    CSC_IContainer* pSecondIContainer;
    CSC_IContainer* pBufferIContainer;
    CSC_PVOID pFirstElement, pSecondElement, pBuffer;
    CSC_DynamicArray arrayBuffer;
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pFirstElement = CSC_DynamicArrayAccessElement(pDynamicArray, firstIndex);
    pSecondElement = CSC_DynamicArrayAccessElement(pDynamicArray, secondIndex);

    if (!pFirstElement || !pSecondElement)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (firstIndex == secondIndex)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (pDynamicArray->pNestedContainerVTable)
    {
        if (!CSC_IAllocatorIsUsable(pDynamicArray->pIAllocator))
        {
            return CSC_STATUS_GENERAL_FAILURE;
        }

        CSC_DynamicArrayZeroMemory(&arrayBuffer);
        status = CSC_DynamicArrayInitializeCopyImpl(&arrayBuffer, pDynamicArray, (CSC_BOOLEAN)FALSE);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        pFirstElement = CSC_DynamicArrayAccessElement(&arrayBuffer, firstIndex);
        pSecondElement = CSC_DynamicArrayAccessElement(&arrayBuffer, secondIndex);
        pBuffer = CSC_IAllocatorAlloc(arrayBuffer.pIAllocator, arrayBuffer.elementSize);

        if (!pBuffer)
        {
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return CSC_STATUS_MEMORY_NOT_ALLOCATED;
        }

        pFirstIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pFirstElement, csc_bit_IContainer);
        pSecondIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pSecondElement, csc_bit_IContainer);

        if (!pFirstIContainer || !pSecondIContainer)
        {
            CSC_IAllocatorFree(arrayBuffer.pIAllocator, pBuffer, arrayBuffer.elementSize);
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return CSC_STATUS_GENERAL_FAILURE;
        }

        CSC_MemoryUtilsSetZeroMemory(pBuffer, arrayBuffer.elementSize);
        status = arrayBuffer.pNestedContainerVTable->pInitialize(pBuffer, arrayBuffer.pNestedContainerVTable->pGetElementSize(pSecondIContainer), arrayBuffer.pIAllocator);

        if (status != CSC_STATUS_SUCCESS)
        {
            CSC_IAllocatorFree(arrayBuffer.pIAllocator, pBuffer, arrayBuffer.elementSize);
            CSC_DynamicArrayDestroy(&arrayBuffer);
            return status;
        }

        pBufferIContainer = (CSC_IContainer*)CSC_IBaseInterfaceGetInterface((CONST CSC_IBaseInterface* CONST)pBuffer, csc_bit_IContainer);

        do
        {
            status = arrayBuffer.pNestedContainerVTable->pMove(pBufferIContainer, pSecondIContainer);

            if (status != CSC_STATUS_SUCCESS)
            {
                break;
            }

            status = arrayBuffer.pNestedContainerVTable->pMove(pSecondIContainer, pFirstIContainer);

            if (status != CSC_STATUS_SUCCESS)
            {
                break;
            }

            status = arrayBuffer.pNestedContainerVTable->pMove(pFirstIContainer, pBufferIContainer);

        } while (FALSE);

        arrayBuffer.pNestedContainerVTable->pDestroy(pBufferIContainer);
        CSC_IAllocatorFree(arrayBuffer.pIAllocator, pBuffer, arrayBuffer.elementSize);

        if (status == CSC_STATUS_SUCCESS)
        {
            oldReserve = pDynamicArray->reservedSpace;
            pBuffer = pDynamicArray->pData;

            pDynamicArray->reservedSpace = arrayBuffer.reservedSpace;
            pDynamicArray->pData = arrayBuffer.pData;
            
            arrayBuffer.reservedSpace = oldReserve;
            arrayBuffer.pData = pBuffer;
        }

        CSC_DynamicArrayDestroy(&arrayBuffer);

        if (status == CSC_STATUS_SUCCESS && pDynamicArray->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pDynamicArray->pIIterator);
        }

        return status;
    }
    else
    {
        return CSC_MemoryUtilsSwapValues(pFirstElement, pSecondElement, pDynamicArray->elementSize, pDynamicArray->pIAllocator);
    }
}

static CSC_PVOID CSCMETHOD CSC_DynamicArrayIContainerAccessElement(_In_ CONST CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T index)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayAccessElement(pDynamicArray, index);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerIsValid(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayIsValid(pDynamicArray);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerIsEmpty(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayIsEmpty(pDynamicArray);
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIContainerIsElementContainer(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_DynamicArrayGetNestedContainerVTable(pDynamicArray)) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIContainerGetSize(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_CONTAINER_INVALID_LENGTH;
    }
    else
    {
        return CSC_DynamicArrayGetSize(pDynamicArray);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIContainerGetElementSize(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_SIZE_T)0;
    }
    else
    {
        return CSC_DynamicArrayGetElementSize(pDynamicArray);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIContainerGetMaxElements(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_CONTAINER_INVALID_LENGTH;
    }
    else
    {
        return CSC_DynamicArrayGetMaxElements(pDynamicArray);
    }
}

static CSC_IAllocator* CSCMETHOD CSC_DynamicArrayIContainerGetIAllocator(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_IAllocator*)NULL;
    }
    else
    {
        return CSC_DynamicArrayGetIAllocator(pDynamicArray);
    }
}

static CONST CSC_IContainerVirtualTable* CSCMETHOD CSC_DynamicArrayIContainerGetNestedContainerVTable(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIContainerGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CONST CSC_IContainerVirtualTable*)NULL;
    }
    else
    {
        return CSC_DynamicArrayGetNestedContainerVTable(pDynamicArray);
    }
}


static CSC_DynamicArray* CSCMETHOD CSC_DynamicArrayIIterableGetObjectPointer(_In_ CONST  CSC_IIterable* CONST pThis)
{
    if (!pThis || pThis->pIIterableVirtualTable != &g_dynamicArrayVirtualTable.iterableInterfaceVTable)
    {
        return (CSC_DynamicArray*)NULL;
    }
    else
    {
        return (CSC_DynamicArray*)((CONST CSC_BYTE* CONST)pThis - CSC_OFFSETOF(CSC_DynamicArray, iterableInterface));
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIIterableRegisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pIIterator || CSC_DynamicArrayIsValid(pDynamicArray) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pDynamicArray->pIIterator)
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }
    else
    {
        pDynamicArray->pIIterator = (CSC_IIterator*)pIIterator;
        return CSC_STATUS_SUCCESS;
    }
}

static CSC_STATUS CSCMETHOD CSC_DynamicArrayIIterableUnregisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator)
{
    CSC_DynamicArray* CONST pDynamicArray = (CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (CSC_DynamicArrayIsValid(pDynamicArray) != CSC_STATUS_SUCCESS || !pDynamicArray->pIIterator || pDynamicArray->pIIterator != pIIterator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        pDynamicArray->pIIterator = (CSC_IIterator*)NULL;
        return CSC_STATUS_SUCCESS;
    }
}

static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableFirstElement(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayFront(pDynamicArray);
    }
}

static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableNextElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray || currentIndex == CSC_CONTAINER_INVALID_INDEX)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayAccessElement(pDynamicArray, currentIndex + (CSC_SIZE_T)1);
    }
}

static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableLastElement(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayBack(pDynamicArray);
    }
}

static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterablePreviousElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray || !currentIndex)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayAccessElement(pDynamicArray, currentIndex - (CSC_SIZE_T)1);
    }
}

static CSC_PVOID CSCMETHOD CSC_DynamicArrayIIterableGetElementAt(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T index, _In_opt_ CONST CSC_SIZE_T currentIndex, _In_opt_ CONST CSC_PCVOID pCurrentElement)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return CSC_DynamicArrayAccessElement(pDynamicArray, index);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIIterableGetElementCount(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return CSC_CONTAINER_INVALID_LENGTH;
    }
    else
    {
        return CSC_DynamicArrayGetSize(pDynamicArray);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_DynamicArrayIIterableGetElementSize(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_DynamicArray* CONST pDynamicArray = (CONST CSC_DynamicArray* CONST)CSC_DynamicArrayIIterableGetObjectPointer(pThis);

    if (!pDynamicArray)
    {
        return (CSC_SIZE_T)0;
    }
    else
    {
        return CSC_DynamicArrayGetElementSize(pDynamicArray);
    }
}


CONST CSC_IContainerVirtualTable* CSCAPI CSC_DynamicArrayGetIContainerVTable()
{
    return &g_dynamicArrayVirtualTable.containerInterfaceVTable;
}
