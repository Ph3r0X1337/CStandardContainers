#include "AString.h"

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

static CSC_STATUS CSCMETHOD CSC_AStringInitializeSequenceImpl(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_PVOID pIAllocator, _In_ CONST CSC_BOOLEAN validate);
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
        if (!pSequence[iterator])
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
    }

    return CSC_STATUS_SUCCESS;
}
    

CSC_STATUS CSCMETHOD CSC_AStringInitialize(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)0;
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

    pThis->cachedLength = (CSC_SIZE_T)0;
    pThis->pIIterator = (CSC_IIterator*)NULL;

    return CSC_STATUS_SUCCESS;
}

static CSC_STATUS CSCMETHOD CSC_AStringInitializeSequenceImpl(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_PVOID pIAllocator, _In_ CONST CSC_BOOLEAN validate)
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
    else
    {
        pThis->cachedLength = numOfElements;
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

    return CSC_AStringInitializeSequenceImpl(pThis, length, pCStr, pIAllocator, (CSC_BOOLEAN)FALSE);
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
    CSC_SIZE_T arrayStringLength;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayReserve(&pThis->stringData, numOfElements + (CSC_SIZE_T)1);

    if (status == CSC_STATUS_SUCCESS)
    {
        if (pThis->cachedLength == CSC_STRING_INVALID_LENGTH)
        {
            arrayStringLength = CSC_DynamicArrayGetSize(&pThis->stringData) - (CSC_SIZE_T)1;
            pThis->cachedLength = CSC_StringUtilsStrLenAnsiString((CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData), arrayStringLength, (CSC_BOOLEAN)TRUE);
        }

        if (pThis->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pThis->pIIterator);
        }
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringShrinkToFit(_Inout_ CSC_AString* CONST pThis)
{
    CSC_SIZE_T arrayStringLength;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayShrinkToFit(&pThis->stringData);

    if (status == CSC_STATUS_SUCCESS)
    {
        if (pThis->cachedLength == CSC_STRING_INVALID_LENGTH)
        {
            arrayStringLength = CSC_DynamicArrayGetSize(&pThis->stringData) - (CSC_SIZE_T)1;
            pThis->cachedLength = CSC_StringUtilsStrLenAnsiString((CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData), arrayStringLength, (CSC_BOOLEAN)TRUE);
        }

        if (pThis->pIIterator)
        {
            CSC_IIteratorUpdateIteration(pThis->pIIterator);
        }
    }

    return status;
}

CSC_STATUS CSCMETHOD CSC_AStringRepair(_Inout_ CSC_AString* CONST pThis)
{
    CSC_STATUS status;
    CSC_SIZE_T initialArrayLength, length, arrayStringLength;
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)0;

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
                pThis->cachedLength = CSC_STRING_INVALID_LENGTH;

                if (pThis->pIIterator)
                {
                    CSC_IIteratorInvalidateIteration(pThis->pIIterator);
                }

                return status;
            }
        }

        status = CSC_DynamicArrayPushElement(&pThis->stringData, (CSC_PCVOID)&nullTerminator);
        pThis->cachedLength = (status == CSC_STATUS_SUCCESS) ? (CSC_SIZE_T)0 : CSC_STRING_INVALID_LENGTH;

        if (pThis->pIIterator)
        {
            CSC_IIteratorInvalidateIteration(pThis->pIIterator);
        }

        return status;
    }

    arrayStringLength = initialArrayLength - (CSC_SIZE_T)1;
    length = CSC_StringUtilsStrLenAnsiString((CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData), arrayStringLength, (CSC_BOOLEAN)TRUE);

    switch (length)
    {
        case arrayStringLength:
        {
            pThis->cachedLength = length;

            return CSC_STATUS_SUCCESS;
        }

        case CSC_STRING_INVALID_LENGTH:
        {
            if (arrayStringLength == CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
            {
                status = CSC_DynamicArrayReplaceRange(&pThis->stringData, arrayStringLength, (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator);
                pThis->cachedLength = (status == CSC_STATUS_SUCCESS) ? arrayStringLength : CSC_STRING_INVALID_LENGTH;
            }
            else
            {
                status = CSC_DynamicArrayPushElement(&pThis->stringData, (CSC_PCVOID)&nullTerminator);
                pThis->cachedLength = (status == CSC_STATUS_SUCCESS) ? initialArrayLength : CSC_STRING_INVALID_LENGTH;
            }

            if (pThis->pIIterator)
            {
                CSC_IIteratorInvalidateIteration(pThis->pIIterator);
            }

            return status;
        }

        default:
        {
            if (length > arrayStringLength)
            {
                break;
            }

            status = CSC_DynamicArrayResize(&pThis->stringData, length + (CSC_SIZE_T)1);

            if (status == CSC_STATUS_SUCCESS)
            {
                pThis->cachedLength = length;

                if (pThis->pIIterator)
                {
                    CSC_IIteratorUpdateIteration(pThis->pIIterator);
                }
            }
            else
            {
                pThis->cachedLength = CSC_STRING_INVALID_LENGTH;

                if (pThis->pIIterator)
                {
                    CSC_IIteratorInvalidateIteration(pThis->pIIterator);
                }
            }

            return status;
        }
    }

    return CSC_STATUS_GENERAL_FAILURE;
}