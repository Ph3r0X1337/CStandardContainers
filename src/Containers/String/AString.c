#include "AString.h"
#include "../../Utils/MemoryUtils.h"

typedef struct S_CSC_AStringVirtualTable
{
    CSC_IBaseInterfaceVirtualTable baseInterfaceVTable;
    CSC_IContainerVirtualTable containerInterfaceVTable;
    CSC_IIterableVirtualTable iterableInterfaceVTable;
} CSC_AStringVirtualTable;

static CSC_PCVOID CSCMETHOD CSC_AStringIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType);

static CSC_STATUS CSCMETHOD CSC_AStringIContainerInitialize(_When_(return == CSC_STATUS_SUCCESS, _Out_) CONST CSC_PVOID pMemoryBaseAddress, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_IAllocator* CONST pIAllocator);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerErase(_Inout_ CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerDestroy(_Inout_ CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerCopy(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_IContainer* CONST pSrc);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerMove(_Inout_ CSC_IContainer* CONST pThis, _Inout_ CSC_IContainer* CONST pSrc);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerInsertRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_opt_ CONST CSC_PCVOID pElements);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerRemoveRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerSwapValues(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T secondIndex);
static CSC_PVOID CSCMETHOD CSC_AStringIContainerAccessElement(_In_ CONST CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T index);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerIsValid(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerIsEmpty(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerIsElementContainer(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_AStringIContainerGetSize(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_AStringIContainerGetElementSize(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_AStringIContainerGetMaxElements(_In_ CONST CSC_IContainer* CONST pThis);
static CSC_IAllocator* CSCMETHOD CSC_AStringIContainerGetIAllocator(_In_ CONST CSC_IContainer* CONST pThis);
static CONST CSC_IContainerVirtualTable* CSCMETHOD CSC_AStringIContainerGetNestedContainerVTable(_In_ CONST CSC_IContainer* CONST pThis);

static CSC_STATUS CSCMETHOD CSC_AStringIIterableRegisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator);
static CSC_STATUS CSCMETHOD CSC_AStringIIterableUnregisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator);
static CSC_PVOID CSCMETHOD CSC_AStringIIterableFirstElement(_In_ CONST CSC_IIterable* CONST pThis);
static CSC_PVOID CSCMETHOD CSC_AStringIIterableNextElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement);
static CSC_PVOID CSCMETHOD CSC_AStringIIterableLastElement(_In_ CONST CSC_IIterable* CONST pThis);
static CSC_PVOID CSCMETHOD CSC_AStringIIterablePreviousElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement);
static CSC_PVOID CSCMETHOD CSC_AStringIIterableGetElementAt(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T index, _In_opt_ CONST CSC_SIZE_T currentIndex, _In_opt_ CONST CSC_PCVOID pCurrentElement);
static CSC_SIZE_T CSCMETHOD CSC_AStringIIterableGetElementCount(_In_ CONST CSC_IIterable* CONST pThis);
static CSC_SIZE_T CSCMETHOD CSC_AStringIIterableGetElementSize(_In_ CONST CSC_IIterable* CONST pThis);

static CONST CSC_AStringVirtualTable g_aStringVirtualTable =
{
    {
        CSC_AStringIBaseInterfaceGetInterface
    },
    {
        CSC_AStringIContainerInitialize,
        CSC_AStringIContainerErase,
        CSC_AStringIContainerDestroy,
        CSC_AStringIContainerCopy,
        CSC_AStringIContainerMove,
        CSC_AStringIContainerInsertRange,
        CSC_AStringIContainerRemoveRange,
        CSC_AStringIContainerSwapValues,
        CSC_AStringIContainerAccessElement,
        CSC_AStringIContainerIsValid,
        CSC_AStringIContainerIsEmpty,
        CSC_AStringIContainerIsElementContainer,
        CSC_AStringIContainerGetSize,
        CSC_AStringIContainerGetElementSize,
        CSC_AStringIContainerGetMaxElements,
        CSC_AStringIContainerGetIAllocator,
        CSC_AStringIContainerGetNestedContainerVTable
    },
    {
        CSC_AStringIIterableRegisterIterator,
        CSC_AStringIIterableUnregisterIterator,
        CSC_AStringIIterableFirstElement,
        CSC_AStringIIterableNextElement,
        CSC_AStringIIterableLastElement,
        CSC_AStringIIterablePreviousElement,
        CSC_AStringIIterableGetElementAt,
        CSC_AStringIIterableGetElementCount,
        CSC_AStringIIterableGetElementSize
    }
};


static CSC_STATUS CSCAPI CSC_AStringIsValidSequence(_In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);

static CSC_STATUS CSCMETHOD CSC_AStringInitializeSequenceImpl(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringZeroMemory(_Out_ CSC_AString* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringAssignSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringReplaceSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringInsertSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_SIZE_T CSCMETHOD CSC_AStringFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN reverseDir, _In_ CONST CSC_BOOLEAN reverseIndexDir, _In_ CONST CSC_BOOLEAN validate);
static CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringEndsWithSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringCompareWithSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN strict, _In_ CONST CSC_BOOLEAN validate);


static CSC_STATUS CSCAPI CSC_AStringIsValidSequence(_In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    CSC_SIZE_T iterator;

    if (!pSequence && numOfElements || numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
    {
        if (pSequence[iterator] == CSC_STRING_NULL_TERMINATOR)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
    }

    return CSC_STATUS_SUCCESS;
}
    

CSC_STATUS CSCMETHOD CSC_AStringInitialize(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    CONST CSC_CHAR nullTerminator = CSC_STRING_NULL_TERMINATOR;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status == CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_AStringZeroMemory(pThis);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!pThis || !CSC_IAllocatorIsUsable(pIAllocator))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInitializeSize(&pThis->stringData, sizeof(CSC_CHAR), (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator, pIAllocator, (CONST CSC_IContainerVirtualTable*)NULL);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    pThis->baseInterface.pIBaseInterfaceVirtualTable = &g_aStringVirtualTable.baseInterfaceVTable;
    pThis->containerInterface.pIContainerVirtualTable = &g_aStringVirtualTable.containerInterfaceVTable;
    pThis->iterableInterface.pIIterableVirtualTable = &g_aStringVirtualTable.iterableInterfaceVTable;

    pThis->pIIterator = (CSC_IIterator*)NULL;

    return CSC_STATUS_SUCCESS;
}

static CSC_STATUS CSCMETHOD CSC_AStringInitializeSequenceImpl(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_ CONST CSC_BOOLEAN validate)
{
    CSC_STATUS status = CSC_AStringInitialize(pThis, pIAllocator);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (validate)
    {
        if (CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS)
        {
            CSC_AStringDestroy(pThis);
            return CSC_STATUS_INVALID_PARAMETER;
        }
    }

    status = CSC_DynamicArrayInsertRange(&pThis->stringData, (CSC_SIZE_T)0, numOfElements, pSequence);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_AStringDestroy(pThis);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringInitializeSequence(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    return CSC_AStringInitializeSequenceImpl(pThis, numOfElements, pSequence, pIAllocator, (CSC_BOOLEAN)TRUE);
}

CSC_STATUS CSCMETHOD CSC_AStringInitializeCString(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInitializeSequenceImpl(pThis, length, pCStr, pIAllocator, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringInitializeCopy(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    CSC_STATUS status = CSC_AStringInitialize(pThis, pIAllocator);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_AStringCopy(pThis, pSrc);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_AStringDestroy(pThis);
    }

    return status;
}


CSC_STATUS CSCMETHOD CSC_AStringReserve(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements)
{
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (numOfElements + (CSC_SIZE_T)1 <= CSC_DynamicArrayGetCapacity(&pThis->stringData))
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayReserve(&pThis->stringData, numOfElements + (CSC_SIZE_T)1);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorUpdateIteration(pThis->pIIterator);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringShrinkToFit(_Inout_ CSC_AString* CONST pThis)
{
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayShrinkToFit(&pThis->stringData);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorUpdateIteration(pThis->pIIterator);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringRepair(_Inout_ CSC_AString* CONST pThis)
{
    CSC_STATUS status;
    CSC_SIZE_T initialArrayLength, length, arrayStringLength;
    CONST CSC_CHAR nullTerminator = CSC_STRING_NULL_TERMINATOR;

    if (!pThis || pThis->baseInterface.pIBaseInterfaceVirtualTable != &g_aStringVirtualTable.baseInterfaceVTable || pThis->containerInterface.pIContainerVirtualTable != &g_aStringVirtualTable.containerInterfaceVTable || pThis->iterableInterface.pIIterableVirtualTable != &g_aStringVirtualTable.iterableInterfaceVTable || CSC_DynamicArrayGetElementSize(&pThis->stringData) != sizeof(CSC_CHAR))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    initialArrayLength = CSC_DynamicArrayGetSize(&pThis->stringData);

    if (!initialArrayLength || initialArrayLength - (CSC_SIZE_T)1 > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
    {
        if (initialArrayLength)
        {
            status = CSC_DynamicArrayErase(&pThis->stringData);

            if (status != CSC_STATUS_SUCCESS)
            {
                if (pThis->pIIterator)
                {
                    CSC_IIteratorInvalidateIteration(pThis->pIIterator);
                }

                return status;
            }
        }

        status = CSC_DynamicArrayPushElement(&pThis->stringData, (CSC_PCVOID)&nullTerminator);

        if (pThis->pIIterator)
        {
            CSC_IIteratorInvalidateIteration(pThis->pIIterator);
        }

        return status;
    }

    arrayStringLength = initialArrayLength - (CSC_SIZE_T)1;
    length = CSC_StringUtilsStrLenAnsiString((CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData), arrayStringLength, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        if (arrayStringLength == CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
        {
            status = CSC_DynamicArrayReplaceRange(&pThis->stringData, arrayStringLength, (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator);
        }
        else
        {
            status = CSC_DynamicArrayPushElement(&pThis->stringData, (CSC_PCVOID)&nullTerminator);
        }

        if (pThis->pIIterator)
        {
            CSC_IIteratorInvalidateIteration(pThis->pIIterator);
        }
    }
    else
    {
        if (length > arrayStringLength)
        {
            return CSC_STATUS_GENERAL_FAILURE;
        }

        status = CSC_DynamicArrayResize(&pThis->stringData, length + (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator);

        if (pThis->pIIterator)
        {
            if (status == CSC_STATUS_SUCCESS)
            {
                CSC_IIteratorUpdateIteration(pThis->pIIterator);
            }
            else
            {
                CSC_IIteratorInvalidateIteration(pThis->pIIterator);
            }
        }
    }

    return status;
}


CSC_STATUS CSCMETHOD CSC_AStringDestroy(_Inout_ CSC_AString* CONST pThis)
{
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayErase(&pThis->stringData);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (pThis->pIIterator)
    {
        CSC_IIteratorOnDestruction(pThis->pIIterator);
    }

    return CSC_AStringZeroMemory(pThis);
}

CSC_STATUS CSCMETHOD CSC_AStringErase(_Inout_ CSC_AString* CONST pThis)
{
    CONST CSC_CHAR nullTerminator = CSC_STRING_NULL_TERMINATOR;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayCopyArray(&pThis->stringData, sizeof(CSC_CHAR), (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator, (CONST CSC_IContainerVirtualTable*)NULL);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return status;
}

static CSC_STATUS CSCMETHOD CSC_AStringZeroMemory(_Out_ CSC_AString* CONST pThis)
{
    if (!pThis)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    CSC_MemoryUtilsSetZeroMemory((CSC_PVOID)&pThis->stringData, sizeof(pThis->stringData));

    pThis->baseInterface.pIBaseInterfaceVirtualTable = (CONST CSC_IBaseInterfaceVirtualTable*)NULL;
    pThis->containerInterface.pIContainerVirtualTable = (CONST CSC_IContainerVirtualTable*)NULL;
    pThis->iterableInterface.pIIterableVirtualTable = (CONST CSC_IIterableVirtualTable*)NULL;

    pThis->pIIterator = (CSC_IIterator*)NULL;

    return CSC_STATUS_SUCCESS;
}


CSC_CHAR* CSCMETHOD CSC_AStringAccessElement(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T index)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || index >= length)
    {
        return (CSC_CHAR*)NULL;
    }
    else
    {
        return (CSC_CHAR*)CSC_DynamicArrayAccessElement(&pThis->stringData, index);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringAssignSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringAssignSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringAssignSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    CSC_AString stringBuffer;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_AStringInitializeSequenceImpl(&stringBuffer, numOfElements, pSequence, (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData), validate);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_AStringCopy(pThis, &stringBuffer);
    CSC_AStringDestroy(&stringBuffer);

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringAssignCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringAssignSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringCopy(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CSC_SIZE_T lengthBuffer;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (pThis == pSrc)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_AStringIsValid(pSrc, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayCopy(&pThis->stringData, &pSrc->stringData);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringMove(_Inout_ CSC_AString* CONST pThis, _Inout_ CSC_AString* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_AStringCopy(pThis, pSrc);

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
        CSC_AStringErase(pSrc);
        return CSC_STATUS_SUCCESS;
    }
}


CSC_STATUS CSCMETHOD CSC_AStringFill(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR value)
{
    CSC_DynamicArray arrayBuffer;
    CONST CSC_CHAR nullTerminator = CSC_STRING_NULL_TERMINATOR;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_AStringErase(pThis);
    }

    if (numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING || value == CSC_STRING_NULL_TERMINATOR)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInitializeSize(&arrayBuffer, sizeof(CSC_CHAR), numOfElements, (CSC_PCVOID)&value, (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData), (CONST CSC_IContainerVirtualTable*)NULL);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayPushElement(&arrayBuffer, (CSC_PCVOID)&nullTerminator);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(&arrayBuffer);
        return status;
    }

    status = CSC_DynamicArrayCopy(&pThis->stringData, &arrayBuffer);
    CSC_DynamicArrayDestroy(&arrayBuffer);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringFillRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR value)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || firstIndex >= length || numOfElements > length - firstIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (value == CSC_STRING_NULL_TERMINATOR)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (sizeof(CSC_CHAR) != (CSC_SIZE_T)1)
        {
            return CSC_MemoryUtilsSetArrayValue(CSC_DynamicArrayAccessElement(&pThis->stringData, firstIndex), (CSC_PCVOID)&value, sizeof(CSC_CHAR), numOfElements);
        }
        else
        {
            return CSC_MemoryUtilsSetMemory(CSC_DynamicArrayAccessElement(&pThis->stringData, firstIndex), (CSC_BYTE)value, numOfElements);
        }
    }
}


CSC_STATUS CSCMETHOD CSC_AStringReplaceSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringReplaceSequenceImpl(pThis, replaceIndex, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringReplaceSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || replaceIndex >= length || numOfElements > length - replaceIndex || (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_MemoryUtilsCopyMemory(CSC_DynamicArrayAccessElement(&pThis->stringData, replaceIndex), (CSC_PCVOID)pSequence, numOfElements * sizeof(CSC_CHAR));
    }
}

CSC_STATUS CSCMETHOD CSC_AStringReplaceCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringReplaceSequenceImpl(pThis, replaceIndex, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringReplaceString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringReplaceSequenceImpl(pThis, replaceIndex, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringInsertSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringInsertSequenceImpl(pThis, insertIndex, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringInsertSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    CSC_STATUS status;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || insertIndex > length || length + numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInsertRange(&pThis->stringData, insertIndex, numOfElements, (CSC_PCVOID)pSequence);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorOnInsertion(pThis->pIIterator, insertIndex, numOfElements, length + numOfElements);
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringInsertCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertSequenceImpl(pThis, insertIndex, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringInsertString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertSequenceImpl(pThis, insertIndex, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringAppendSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    CONST CSC_SIZE_T insertIndex = CSC_AStringGetLength(pThis);

    if (insertIndex == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertSequence(pThis, insertIndex, numOfElements, pSequence);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringAppendCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T insertIndex = CSC_AStringGetLength(pThis);

    if (insertIndex == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertCString(pThis, insertIndex, pCStr);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringAppendString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T insertIndex = CSC_AStringGetLength(pThis);

    if (insertIndex == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertString(pThis, insertIndex, pSrc);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringPrependSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringInsertSequence(pThis, (CSC_SIZE_T)0, numOfElements, pSequence);
}

CSC_STATUS CSCMETHOD CSC_AStringPrependCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    return CSC_AStringInsertCString(pThis, (CSC_SIZE_T)0, pCStr);
}

CSC_STATUS CSCMETHOD CSC_AStringPrependString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    return CSC_AStringInsertString(pThis, (CSC_SIZE_T)0, pSrc);
}


CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstring(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex)
{
    if (firstIndex > lastIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringReduceToSubstringRange(pThis, firstIndex, lastIndex - firstIndex + (CSC_SIZE_T)1);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstringRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements)
{
    CSC_STATUS status;
    CSC_AString stringBuffer;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || firstIndex >= length || numOfElements > length - firstIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!firstIndex && numOfElements == length)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_AStringInitializeSequence(&stringBuffer, numOfElements, (CONST CSC_CHAR*)CSC_DynamicArrayAccessElement(&pThis->stringData, firstIndex), (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData));

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_AStringCopy(pThis, &stringBuffer);
    CSC_AStringDestroy(&stringBuffer);

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringRemove(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex)
{
    if (firstIndex > lastIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringRemoveRange(pThis, firstIndex, lastIndex - firstIndex + (CSC_SIZE_T)1);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringRemoveRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements)
{
    CSC_STATUS status;
    CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || numOfElements > length - removeIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayRemoveRange(&pThis->stringData, removeIndex, numOfElements);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorOnRemoval(pThis->pIIterator, removeIndex, numOfElements, length - numOfElements);
    }

    return status;
}


CSC_STATUS CSCMETHOD CSC_AStringReverse(_Inout_ CSC_AString* CONST pThis)
{
    CSC_STATUS status;
    CSC_DynamicArray arrayBuffer;
    CONST CSC_CHAR nullTerminator = CSC_STRING_NULL_TERMINATOR;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (length <= (CSC_SIZE_T)1)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayInitializeArray(&arrayBuffer, sizeof(CSC_CHAR), length, (CSC_PCVOID)CSC_DynamicArrayFront(&pThis->stringData), (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData), (CONST CSC_IContainerVirtualTable*)NULL);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayReverse(&arrayBuffer);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(&arrayBuffer);
        return status;
    }

    status = CSC_DynamicArrayPushElement(&arrayBuffer, (CSC_PVOID)&nullTerminator);

    if (status != CSC_STATUS_SUCCESS)
    {
        CSC_DynamicArrayDestroy(&arrayBuffer);
        return status;
    }

    status = CSC_DynamicArrayCopy(&pThis->stringData, &arrayBuffer);
    CSC_DynamicArrayDestroy(&arrayBuffer);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return status;
}


CSC_SIZE_T CSCMETHOD CSC_AStringFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE);
}

static CSC_SIZE_T CSCMETHOD CSC_AStringFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN reverseDir, _In_ CONST CSC_BOOLEAN reverseIndexDir, _In_ CONST CSC_BOOLEAN validate)
{
    CSC_STATUS status;
    CSC_SIZE_T iterator;
    CONST CSC_CHAR* pCompareBase;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || (!length && numOfElements) || (length && !numOfElements) || numOfElements > length || (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS))
    {
        return CSC_STRING_INVALID_INDEX;
    }

    pCompareBase = (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData);

    for (iterator = (CSC_SIZE_T)0; iterator <= length - numOfElements; ++iterator)
    {
        if (reverseDir)
        {
            status = CSC_MemoryUtilsCompareMemory((CSC_PCVOID)&pCompareBase[length - numOfElements - iterator], (CSC_PCVOID)pSequence, numOfElements * sizeof(CSC_CHAR));

            if (status == CSC_STATUS_SUCCESS)
            {
                return ((reverseIndexDir) ? iterator : length - numOfElements - iterator);
            }
        }
        else
        {
            status = CSC_MemoryUtilsCompareMemory((CSC_PCVOID)&pCompareBase[iterator], (CSC_PCVOID)pSequence, numOfElements * sizeof(CSC_CHAR));

            if (status == CSC_STATUS_SUCCESS)
            {
                return ((reverseIndexDir) ? length - numOfElements - iterator : iterator);
            }
        }
    }

    return CSC_STRING_INVALID_INDEX;
}

CSC_SIZE_T CSCMETHOD CSC_AStringFindCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STRING_INVALID_INDEX;
    }
    else
    {
        return CSC_AStringFindSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
    }
}

CSC_SIZE_T CSCMETHOD CSC_AStringFindString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STRING_INVALID_INDEX;
    }
    else
    {
        return CSC_AStringFindSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
    }
}


CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringRFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    return CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE, validate);
}

CSC_SIZE_T CSCMETHOD CSC_AStringRFindCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STRING_INVALID_INDEX;
    }
    else
    {
        return CSC_AStringRFindSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_SIZE_T CSCMETHOD CSC_AStringRFindString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STRING_INVALID_INDEX;
    }
    else
    {
        return CSC_AStringRFindSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringContainsSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindSequence(pThis, numOfElements, pSequence) != CSC_STRING_INVALID_INDEX) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

CSC_STATUS CSCMETHOD CSC_AStringContainsCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindCString(pThis, pCStr) != CSC_STRING_INVALID_INDEX) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

CSC_STATUS CSCMETHOD CSC_AStringContainsString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindString(pThis, pSrc) != CSC_STRING_INVALID_INDEX) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}


CSC_STATUS CSCMETHOD CSC_AStringStartsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindSequence(pThis, numOfElements, pSequence) == (CSC_SIZE_T)0) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

CSC_STATUS CSCMETHOD CSC_AStringStartsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindCString(pThis, pCStr) == (CSC_SIZE_T)0) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

CSC_STATUS CSCMETHOD CSC_AStringStartsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindString(pThis, pSrc) == (CSC_SIZE_T)0) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}


CSC_STATUS CSCMETHOD CSC_AStringEndsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringEndsWithSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringEndsWithSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)TRUE, validate) == (CSC_SIZE_T)0) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

CSC_STATUS CSCMETHOD CSC_AStringEndsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringEndsWithSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringEndsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringEndsWithSequenceImpl(pThis, length, (CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
    }
}
