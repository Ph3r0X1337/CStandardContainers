#include "AString.h"
#include "../../Interfaces/IBaseInterface.h"
#include "../../Utils/MemoryUtils.h"

typedef struct S_CSC_AStringVirtualTable
{
    CSC_IBaseInterfaceVirtualTable baseInterfaceVTable;
    CSC_IContainerVirtualTable containerInterfaceVTable;
    CSC_IIterableVirtualTable iterableInterfaceVTable;
} CSC_AStringVirtualTable;

static CSC_PCVOID CSCMETHOD CSC_AStringIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType);

static CSC_STATUS CSCMETHOD CSC_AStringIContainerInitialize(_Inout_ CONST CSC_PVOID pMemoryBaseAddress, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_IAllocator* CONST pIAllocator);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerErase(_Inout_ CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerDestroy(_Inout_ CSC_IContainer* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerCopy(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_IContainer* CONST pSrc);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerMove(_Inout_ CSC_IContainer* CONST pThis, _Inout_ CSC_IContainer* CONST pSrc);
static CSC_STATUS CSCMETHOD CSC_AStringIContainerInsertRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_PCVOID pElements);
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
static CSC_STATUS CSCAPI CSC_AStringValidateFormatFlags(_In_ CONST CSC_AStringFormatFlags formatFlags);
static CSC_STATUS CSCAPI CSC_AStringBuildUIntSequence(_Inout_ CSC_DynamicArray* CONST pSequenceBuffer, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_BOOLEAN sign, _In_ CONST CSC_UINT value);

static CSC_STATUS CSCMETHOD CSC_AStringInitializeSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringZeroMemory(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis);
static CSC_STATUS CSCMETHOD CSC_AStringAssignSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringReplaceSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringInsertSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringInsertUIntImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_BOOLEAN sign, _In_ CONST CSC_UINT value);
static CSC_SIZE_T CSCMETHOD CSC_AStringFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN reverseDir, _In_ CONST CSC_BOOLEAN reverseIndexDir, _In_ CONST CSC_BOOLEAN validate, _In_ CONST CSC_BOOLEAN singleCheck);
static CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringContainsSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
static CSC_STATUS CSCMETHOD CSC_AStringStartsWithSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate);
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
        if (pSequence[iterator] == (CSC_CHAR)CSC_STRING_NULL_TERMINATOR)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
    }

    return CSC_STATUS_SUCCESS;
}
    

CSC_STATUS CSCMETHOD CSC_AStringInitialize(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)CSC_STRING_NULL_TERMINATOR;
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

    status = CSC_DynamicArrayInitializeSize(&pThis->stringData, (CSC_SIZE_T)sizeof(CSC_CHAR), (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator, pIAllocator, (CONST CSC_IContainerVirtualTable*)NULL);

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

static CSC_STATUS CSCMETHOD CSC_AStringInitializeSequenceImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator, _In_ CONST CSC_BOOLEAN validate)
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

CSC_STATUS CSCMETHOD CSC_AStringInitializeSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    return CSC_AStringInitializeSequenceImpl(pThis, numOfElements, pSequence, pIAllocator, (CSC_BOOLEAN)TRUE);
}

CSC_STATUS CSCMETHOD CSC_AStringInitializeCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_IAllocator* CONST pIAllocator)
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

CSC_STATUS CSCMETHOD CSC_AStringInitializeCopy(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_IAllocator* CONST pIAllocator)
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
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)CSC_STRING_NULL_TERMINATOR;

    if (!pThis || pThis->baseInterface.pIBaseInterfaceVirtualTable != &g_aStringVirtualTable.baseInterfaceVTable || pThis->containerInterface.pIContainerVirtualTable != &g_aStringVirtualTable.containerInterfaceVTable || pThis->iterableInterface.pIIterableVirtualTable != &g_aStringVirtualTable.iterableInterfaceVTable || CSC_DynamicArrayGetElementSize(&pThis->stringData) != (CSC_SIZE_T)sizeof(CSC_CHAR))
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
                CSC_IIteratorOnRemoval(pThis->pIIterator, length, arrayStringLength - length, length);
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
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)CSC_STRING_NULL_TERMINATOR;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_DynamicArrayCopyArray(&pThis->stringData, (CSC_SIZE_T)sizeof(CSC_CHAR), (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator, (CONST CSC_IContainerVirtualTable*)NULL);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return status;
}

static CSC_STATUS CSCMETHOD CSC_AStringZeroMemory(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis)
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

    CSC_AStringZeroMemory(&stringBuffer);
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
    CSC_DynamicArray arrayBuffer = { 0 };
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)CSC_STRING_NULL_TERMINATOR;
    CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!numOfElements)
    {
        return CSC_AStringErase(pThis);
    }

    if (numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING || value == (CSC_CHAR)CSC_STRING_NULL_TERMINATOR)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInitializeSize(&arrayBuffer, (CSC_SIZE_T)sizeof(CSC_CHAR), numOfElements, (CSC_PCVOID)&value, (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData), (CONST CSC_IContainerVirtualTable*)NULL);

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

    status = CSC_DynamicArrayMove(&pThis->stringData, &arrayBuffer);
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

    if (value == (CSC_CHAR)CSC_STRING_NULL_TERMINATOR)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (sizeof(CSC_CHAR) != (CSC_SIZE_T)1)
        {
            return CSC_MemoryUtilsSetArrayValue(CSC_DynamicArrayAccessElement(&pThis->stringData, firstIndex), (CSC_PCVOID)&value, (CSC_SIZE_T)sizeof(CSC_CHAR), numOfElements);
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

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }
    else
    {
        return CSC_MemoryUtilsCopyMemory(CSC_DynamicArrayAccessElement(&pThis->stringData, replaceIndex), (CSC_PCVOID)pSequence, numOfElements * (CSC_SIZE_T)sizeof(CSC_CHAR));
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
    CSC_SIZE_T iterator;
    CSC_CHAR* pIterator = (CSC_CHAR*)NULL;
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)CSC_STRING_NULL_TERMINATOR;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || insertIndex > length || numOfElements > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING - length)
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

    if (insertIndex == length)
    {
        status = CSC_DynamicArrayAppendRange(&pThis->stringData, numOfElements, (CSC_PCVOID)pSequence);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }

        pIterator = (CSC_CHAR*)CSC_DynamicArrayData(&pThis->stringData);

        if (!pIterator)
        {
            if (CSC_DynamicArrayLazyResize(&pThis->stringData, length + (CSC_SIZE_T)1, (CSC_PCVOID)&nullTerminator) == CSC_STATUS_SUCCESS)
            {
                if (pThis->pIIterator)
                {
                    CSC_IIteratorUpdateIteration(pThis->pIIterator);
                }
            }
            else
            {
                if (pThis->pIIterator)
                {
                    CSC_IIteratorInvalidateIteration(pThis->pIIterator);
                }
            }

            return CSC_STATUS_GENERAL_FAILURE;
        }

        for (iterator = (CSC_SIZE_T)0; iterator < numOfElements; ++iterator)
        {
            pIterator[length + iterator] = pIterator[length + iterator + (CSC_SIZE_T)1];
        }

        pIterator[length + numOfElements] = nullTerminator;
    }
    else
    {
        status = CSC_DynamicArrayInsertRange(&pThis->stringData, insertIndex, numOfElements, (CSC_PCVOID)pSequence);
    }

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


static CSC_STATUS CSCAPI CSC_AStringValidateFormatFlags(_In_ CONST CSC_AStringFormatFlags formatFlags)
{
    CONST CSC_BOOLEAN hex_digits = (CSC_BOOLEAN)((formatFlags & CSC_AFF_HEX_DIGITS) ? TRUE : FALSE);
    CONST CSC_BOOLEAN hex_prefix = (CSC_BOOLEAN)((formatFlags & CSC_AFF_HEX_PREFIX) ? TRUE : FALSE);
    CONST CSC_BOOLEAN hex_uppercase = (CSC_BOOLEAN)((formatFlags & CSC_AFF_HEX_UPPERCASE) ? TRUE : FALSE);
    CONST CSC_BOOLEAN binary_digits = (CSC_BOOLEAN)((formatFlags & CSC_AFF_BINARY_DIGITS) ? TRUE : FALSE);
    CONST CSC_BOOLEAN binary_prefix = (CSC_BOOLEAN)((formatFlags & CSC_AFF_BINARY_PREFIX) ? TRUE : FALSE);
    CONST CSC_BOOLEAN left_align = (CSC_BOOLEAN)((formatFlags & CSC_AFF_LEFT_ALIGN) ? TRUE : FALSE);
    CONST CSC_BOOLEAN zero_padding = (CSC_BOOLEAN)((formatFlags & CSC_AFF_ZERO_PADDING) ? TRUE : FALSE);

    if (hex_digits && binary_digits || hex_prefix && !hex_digits || hex_uppercase && !hex_digits || binary_prefix && !binary_digits || left_align && zero_padding)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (formatFlags & ~(CSC_AFF_HEX_DIGITS | CSC_AFF_HEX_PREFIX | CSC_AFF_HEX_UPPERCASE | CSC_AFF_BINARY_DIGITS | CSC_AFF_BINARY_PREFIX | CSC_AFF_LEFT_ALIGN | CSC_AFF_ZERO_PADDING))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_STATUS_SUCCESS;
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringInsertUIntImpl(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_BOOLEAN sign, _In_ CONST CSC_UINT value)
{
    CSC_STATUS status;
    CSC_DynamicArray sequenceBuffer = { 0 };
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || insertIndex > length || minimumWidth > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING - length || CSC_AStringValidateFormatFlags(formatFlags) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    status = CSC_DynamicArrayInitialize(&sequenceBuffer, (CSC_SIZE_T)sizeof(CSC_CHAR), (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData), (CONST CSC_IContainerVirtualTable*)NULL);

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    status = CSC_AStringBuildUIntSequence(&sequenceBuffer, minimumWidth, formatFlags, sign, value);

    if (status == CSC_STATUS_SUCCESS)
    {
        status = CSC_AStringInsertSequenceImpl(pThis, insertIndex, CSC_DynamicArrayGetSize(&sequenceBuffer), (CONST CSC_CHAR*)CSC_DynamicArrayFront(&sequenceBuffer), (CSC_BOOLEAN)FALSE);
    }

    CSC_DynamicArrayDestroy(&sequenceBuffer);

    return status;
}

static CSC_STATUS CSCAPI CSC_AStringBuildUIntSequence(_Inout_ CSC_DynamicArray* CONST pSequenceBuffer, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_BOOLEAN sign, _In_ CONST CSC_UINT value)
{
    CSC_CHAR tempChar;
    CSC_UINT tempValue;
    CSC_SIZE_T canonicalLength;
    CSC_SIZE_T lengthWithPrefix;
    CONST CSC_CHAR prefixes[] = { (CSC_CHAR)'-', (CSC_CHAR)'x', (CSC_CHAR)'0', (CSC_CHAR)'b', (CSC_CHAR)'0' };
    CSC_STATUS status = CSC_DynamicArrayIsEmpty(pSequenceBuffer);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (minimumWidth)
    {
        status = CSC_DynamicArrayReserve(pSequenceBuffer, minimumWidth);

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }
    }

    if (!value)
    {
        tempChar = (CSC_CHAR)'0';
        status = CSC_DynamicArrayPushElement(pSequenceBuffer, (CSC_PCVOID)&tempChar);
    }
    else
    {
        tempValue = value;

        if (formatFlags & CSC_AFF_HEX_DIGITS)
        {
            do
            {
                tempChar = (CSC_CHAR)(tempValue % (CSC_UINT)16);

                if (tempChar < (CSC_CHAR)10)
                {
                    tempChar = tempChar + (CSC_CHAR)'0';
                }
                else
                {
                    tempChar = tempChar - (CSC_CHAR)10 + ((formatFlags & CSC_AFF_HEX_UPPERCASE) ? (CSC_CHAR)'A' : (CSC_CHAR)'a');
                }

                tempValue /= (CSC_UINT)16;
                status = CSC_DynamicArrayPushElement(pSequenceBuffer, (CSC_PCVOID)&tempChar);

            } while (tempValue > 0 && status == CSC_STATUS_SUCCESS);
        }
        else if (formatFlags & CSC_AFF_BINARY_DIGITS)
        {
            do
            {
                tempChar = (CSC_CHAR)((tempValue & (CSC_UINT)1) ? '1' : '0');
                tempValue = tempValue >> (CSC_UINT)1;
                status = CSC_DynamicArrayPushElement(pSequenceBuffer, (CSC_PCVOID)&tempChar);

            } while (tempValue > 0 && status == CSC_STATUS_SUCCESS);
        }
        else
        {
            do
            {
                tempChar = (CSC_CHAR)(tempValue % (CSC_UINT)10) + (CSC_CHAR)'0';
                tempValue /= (CSC_UINT)10;
                status = CSC_DynamicArrayPushElement(pSequenceBuffer, (CSC_PCVOID)&tempChar);

            } while (tempValue > 0 && status == CSC_STATUS_SUCCESS);
        }
    }

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }

    if (!minimumWidth && !sign && !(formatFlags & (CSC_AFF_HEX_PREFIX | CSC_AFF_BINARY_PREFIX)))
    {
        return CSC_DynamicArrayReverse(pSequenceBuffer); 
    }

    canonicalLength = CSC_DynamicArrayGetSize(pSequenceBuffer);
    lengthWithPrefix = canonicalLength;

    if (formatFlags & (CSC_AFF_HEX_PREFIX | CSC_AFF_BINARY_PREFIX))
    {
        lengthWithPrefix += (CSC_SIZE_T)2;
    }
    else if (sign)
    {
        lengthWithPrefix++;
    }

    if (lengthWithPrefix > canonicalLength)
    {
        if (formatFlags & CSC_AFF_HEX_PREFIX)
        {
            status = CSC_DynamicArrayAppendRange(pSequenceBuffer, (CSC_SIZE_T)2, (CSC_PCVOID)&prefixes[1]);
        }
        else if (formatFlags & CSC_AFF_BINARY_PREFIX)
        {
            status = CSC_DynamicArrayAppendRange(pSequenceBuffer, (CSC_SIZE_T)2, (CSC_PCVOID)&prefixes[3]);
        }
        else
        {
            status = CSC_DynamicArrayPushElement(pSequenceBuffer, (CSC_PCVOID)&prefixes[0]);
        }

        if (status != CSC_STATUS_SUCCESS)
        {
            return status;
        }
    }

    if (lengthWithPrefix < minimumWidth)
    {
        if (formatFlags & CSC_AFF_LEFT_ALIGN)
        {
            status = CSC_DynamicArrayPrependRange(pSequenceBuffer, minimumWidth - lengthWithPrefix, (CSC_PCVOID)NULL);

            if (status != CSC_STATUS_SUCCESS)
            {
                return status;
            }

            tempChar = (CSC_CHAR)' ';
            status = CSC_DynamicArrayFillRange(pSequenceBuffer, (CSC_SIZE_T)0, minimumWidth - lengthWithPrefix, (CSC_PCVOID)&tempChar);
        }
        else
        {
            if (formatFlags & CSC_AFF_ZERO_PADDING)
            {
                status = CSC_DynamicArrayInsertRange(pSequenceBuffer, canonicalLength, minimumWidth - lengthWithPrefix, (CSC_PCVOID)NULL);

                if (status != CSC_STATUS_SUCCESS)
                {
                    return status;
                }

                tempChar = (CSC_CHAR)'0';
                status = CSC_DynamicArrayFillRange(pSequenceBuffer, canonicalLength, minimumWidth - lengthWithPrefix, (CSC_PCVOID)&tempChar);
            }
            else
            {
                status = CSC_DynamicArrayAppendRange(pSequenceBuffer, minimumWidth - lengthWithPrefix, (CSC_PCVOID)NULL);

                if (status != CSC_STATUS_SUCCESS)
                {
                    return status;
                }

                tempChar = (CSC_CHAR)' ';
                status = CSC_DynamicArrayFillRange(pSequenceBuffer, lengthWithPrefix, minimumWidth - lengthWithPrefix, (CSC_PCVOID)&tempChar);
            }
        }
    }

    if (status != CSC_STATUS_SUCCESS)
    {
        return status;
    }
    else
    {
        return CSC_DynamicArrayReverse(pSequenceBuffer);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringInsertInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_INT value)
{
    CSC_UINT unsignedValue;
    CSC_BOOLEAN sign = (CSC_BOOLEAN)((value < (CSC_INT)0) ? TRUE : FALSE);

    if (formatFlags & (CSC_AFF_HEX_DIGITS | CSC_AFF_BINARY_DIGITS))
    {
        sign = (CSC_BOOLEAN)FALSE;
        unsignedValue = *(CONST CSC_UINT* CONST)&value;
    }
    else
    {
        unsignedValue = (CSC_UINT)value;

        if (sign)
        {
            unsignedValue = -unsignedValue;
        }
    }

    return CSC_AStringInsertUIntImpl(pThis, insertIndex, minimumWidth, formatFlags, sign, unsignedValue);
}

CSC_STATUS CSCMETHOD CSC_AStringInsertUInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_UINT value)
{
    return CSC_AStringInsertUIntImpl(pThis, insertIndex, minimumWidth, formatFlags, (CSC_BOOLEAN)FALSE, value);
}


CSC_STATUS CSCMETHOD CSC_AStringAppendInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_INT value)
{
    CONST CSC_SIZE_T insertIndex = CSC_AStringGetLength(pThis);

    if (insertIndex == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertInt(pThis, insertIndex, minimumWidth, formatFlags, value);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringAppendUInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_UINT value)
{
    CONST CSC_SIZE_T insertIndex = CSC_AStringGetLength(pThis);

    if (insertIndex == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertUInt(pThis, insertIndex, minimumWidth, formatFlags, value);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringPrependInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_INT value)
{
    return CSC_AStringInsertInt(pThis, (CSC_SIZE_T)0, minimumWidth, formatFlags, value);
}

CSC_STATUS CSCMETHOD CSC_AStringPrependUInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_UINT value)
{
    return CSC_AStringInsertUInt(pThis, (CSC_SIZE_T)0, minimumWidth, formatFlags, value);
}


CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstring(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex)
{
    if (firstIndex > lastIndex || lastIndex >= CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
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

    CSC_AStringZeroMemory(&stringBuffer);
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
    if (firstIndex > lastIndex || lastIndex >= CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING)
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

    if (length == CSC_STRING_INVALID_LENGTH || removeIndex >= length || numOfElements > length - removeIndex)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayLazyRemoveRange(&pThis->stringData, removeIndex, numOfElements);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorOnRemoval(pThis->pIIterator, removeIndex, numOfElements, length - numOfElements);
    }

    return status;
}


CSC_STATUS CSCMETHOD CSC_AStringReverse(_Inout_ CSC_AString* CONST pThis)
{
    CSC_STATUS status;
    CSC_DynamicArray arrayBuffer = { 0 };
    CONST CSC_CHAR nullTerminator = (CSC_CHAR)CSC_STRING_NULL_TERMINATOR;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (length <= (CSC_SIZE_T)1)
    {
        return CSC_STATUS_SUCCESS;
    }

    status = CSC_DynamicArrayInitializeArray(&arrayBuffer, (CSC_SIZE_T)sizeof(CSC_CHAR), length, (CSC_PCVOID)CSC_DynamicArrayFront(&pThis->stringData), (CONST CSC_IAllocator*)CSC_DynamicArrayGetIAllocator(&pThis->stringData), (CONST CSC_IContainerVirtualTable*)NULL);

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

    status = CSC_DynamicArrayMove(&pThis->stringData, &arrayBuffer);
    CSC_DynamicArrayDestroy(&arrayBuffer);

    if (status == CSC_STATUS_SUCCESS && pThis->pIIterator)
    {
        CSC_IIteratorInvalidateIteration(pThis->pIIterator);
    }

    return status;
}


CSC_SIZE_T CSCMETHOD CSC_AStringFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE);
}

static CSC_SIZE_T CSCMETHOD CSC_AStringFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN reverseDir, _In_ CONST CSC_BOOLEAN reverseIndexDir, _In_ CONST CSC_BOOLEAN validate, _In_ CONST CSC_BOOLEAN singleCheck)
{
    CSC_SIZE_T iterator, lastIteration;
    CONST CSC_CHAR* pCompareBase;
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || !length || !numOfElements || numOfElements > length || (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS))
    {
        return CSC_STRING_INVALID_INDEX;
    }

    pCompareBase = (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData);
    lastIteration = (singleCheck) ? (CSC_SIZE_T)0 : length - numOfElements;

    for (iterator = (CSC_SIZE_T)0; iterator <= lastIteration; ++iterator)
    {
        if (reverseDir)
        {
            if (CSC_MemoryUtilsCompareMemory((CSC_PCVOID)&pCompareBase[length - numOfElements - iterator], (CSC_PCVOID)pSequence, numOfElements * (CSC_SIZE_T)sizeof(CSC_CHAR)) == CSC_STATUS_SUCCESS)
            {
                return ((reverseIndexDir) ? iterator : length - numOfElements - iterator);
            }
        }
        else
        {
            if (CSC_MemoryUtilsCompareMemory((CSC_PCVOID)&pCompareBase[iterator], (CSC_PCVOID)pSequence, numOfElements * (CSC_SIZE_T)sizeof(CSC_CHAR)) == CSC_STATUS_SUCCESS)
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
        return CSC_AStringFindSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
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
        return CSC_AStringFindSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE);
    }
}


CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringRFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    return CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE, validate, (CSC_BOOLEAN)FALSE);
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
    return CSC_AStringContainsSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringContainsSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
        else
        {
            return (CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE) != CSC_STRING_INVALID_INDEX) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
        }
    }
}

CSC_STATUS CSCMETHOD CSC_AStringContainsCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringContainsSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringContainsString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringContainsSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringStartsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence)
{
    return CSC_AStringStartsWithSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringStartsWithSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN validate)
{
    CONST CSC_STATUS status = CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE);

    if (status != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
        else
        {
            return (CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE) != CSC_STRING_INVALID_INDEX) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
        }
    }
}

CSC_STATUS CSCMETHOD CSC_AStringStartsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringStartsWithSequenceImpl(pThis, length, pCStr, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringStartsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringStartsWithSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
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
        if (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS)
        {
            return CSC_STATUS_INVALID_PARAMETER;
        }
        else
        {
            return (CSC_AStringFindSequenceImpl(pThis, numOfElements, pSequence, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)TRUE, (CSC_BOOLEAN)FALSE, (CSC_BOOLEAN)TRUE) != CSC_STRING_INVALID_INDEX) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
        }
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
        return CSC_AStringEndsWithSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), (CSC_BOOLEAN)FALSE);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringCompareSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN strict)
{
    return CSC_AStringCompareWithSequenceImpl(pThis, numOfElements, pSequence, strict, (CSC_BOOLEAN)TRUE);
}

static CSC_STATUS CSCMETHOD CSC_AStringCompareWithSequenceImpl(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN strict, _In_ CONST CSC_BOOLEAN validate)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH || (validate && CSC_AStringIsValidSequence(numOfElements, pSequence) != CSC_STATUS_SUCCESS))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (!length && !numOfElements)
    {
        return CSC_STATUS_SUCCESS;
    }

    if ((!length && numOfElements) || (length && !numOfElements) || (strict && length != numOfElements))
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }
    else
    {
        return CSC_MemoryUtilsCompareMemory((CSC_PCVOID)CSC_DynamicArrayFront(&pThis->stringData), (CSC_PCVOID)pSequence, ((length < numOfElements) ? length : numOfElements) * (CSC_SIZE_T)sizeof(CSC_CHAR));
    }
}

CSC_STATUS CSCMETHOD CSC_AStringCompareCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_BOOLEAN strict)
{
    CONST CSC_SIZE_T length = CSC_StringUtilsStrLenAnsiString(pCStr, CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING, (CSC_BOOLEAN)TRUE);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringCompareWithSequenceImpl(pThis, length, pCStr, strict, (CSC_BOOLEAN)FALSE);
    }
}

CSC_STATUS CSCMETHOD CSC_AStringCompareString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_BOOLEAN strict)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pSrc);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringCompareWithSequenceImpl(pThis, length, (CONST CSC_CHAR*)CSC_DynamicArrayFront(&pSrc->stringData), strict, (CSC_BOOLEAN)FALSE);
    }
}


CSC_PVOID CSCMETHOD CSC_AStringData(_In_ CONST CSC_AString* CONST pThis)
{
    return ((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) == CSC_STATUS_SUCCESS) ? CSC_DynamicArrayData(&pThis->stringData) : (CSC_PVOID)NULL);
}

CSC_CHAR* CSCMETHOD CSC_AStringGetCString(_In_ CONST CSC_AString* CONST pThis)
{
    return (CSC_CHAR*)((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) == CSC_STATUS_SUCCESS) ? CSC_DynamicArrayFront(&pThis->stringData) : NULL);
}

CSC_STATUS CSCMETHOD CSC_AStringGetSequenceData(_In_ CONST CSC_AString* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_DynamicArray* CONST pSequenceData)
{
    if (CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS || !pSequenceData)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_DynamicArrayInitializeCopy(pSequenceData, &pThis->stringData);
    }
}


CSC_STATUS CSCMETHOD CSC_AStringIsEmpty(_In_ CONST CSC_AString* CONST pThis)
{
    CONST CSC_SIZE_T length = CSC_AStringGetLength(pThis);

    if (length == CSC_STRING_INVALID_LENGTH)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return (!length) ? CSC_STATUS_SUCCESS : CSC_STATUS_GENERAL_FAILURE;
    }
}

CSC_STATUS CSCMETHOD CSC_AStringIsValid(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_BOOLEAN checkLength)
{
    CSC_SIZE_T length, arrayLength;

    if (!pThis || CSC_DynamicArrayGetElementSize(&pThis->stringData) != (CSC_SIZE_T)sizeof(CSC_CHAR) || pThis->baseInterface.pIBaseInterfaceVirtualTable != &g_aStringVirtualTable.baseInterfaceVTable || pThis->containerInterface.pIContainerVirtualTable != &g_aStringVirtualTable.containerInterfaceVTable || pThis->iterableInterface.pIIterableVirtualTable != &g_aStringVirtualTable.iterableInterfaceVTable)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    arrayLength = CSC_DynamicArrayGetSize(&pThis->stringData);

    if (!arrayLength)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    length = arrayLength - (CSC_SIZE_T)1;

    if (length > CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING || (checkLength && CSC_StringUtilsStrLenAnsiString((CONST CSC_CHAR*)CSC_DynamicArrayFront(&pThis->stringData), length, (CSC_BOOLEAN)TRUE) != length))
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_STATUS_SUCCESS;
    }
}


CSC_SIZE_T CSCMETHOD CSC_AStringGetLength(_In_ CONST CSC_AString* CONST pThis)
{
    return ((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? CSC_STRING_INVALID_LENGTH : CSC_DynamicArrayGetSize(&pThis->stringData) - (CSC_SIZE_T)1);
}

CSC_SIZE_T CSCMETHOD CSC_AStringGetCapacity(_In_ CONST CSC_AString* CONST pThis)
{
    return ((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? CSC_STRING_INVALID_LENGTH : CSC_DynamicArrayGetCapacity(&pThis->stringData) - (CSC_SIZE_T)1);
}

CSC_SIZE_T CSCMETHOD CSC_AStringGetMaxLength(_In_ CONST CSC_AString* CONST pThis)
{
    return ((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? CSC_STRING_INVALID_LENGTH : CSC_MAXIMUM_STRING_LENGTH_ANSI_STRING);
}

CSC_IBaseInterface* CSCMETHOD CSC_AStringGetIBaseInterface(_In_ CONST CSC_AString* CONST pThis)
{
    return (CSC_IBaseInterface*)((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? NULL : &pThis->baseInterface);
}

CSC_IContainer* CSCMETHOD CSC_AStringGetIContainer(_In_ CONST CSC_AString* CONST pThis)
{
    return (CSC_IContainer*)((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? NULL : &pThis->containerInterface);
}

CSC_IIterable* CSCMETHOD CSC_AStringGetIIterable(_In_ CONST CSC_AString* CONST pThis)
{
    return (CSC_IIterable*)((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? NULL : &pThis->iterableInterface);
}

CSC_IAllocator* CSCMETHOD CSC_AStringGetIAllocator(_In_ CONST CSC_AString* CONST pThis)
{
    return ((CSC_AStringIsValid(pThis, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS) ? (CSC_IAllocator*)NULL : CSC_DynamicArrayGetIAllocator(&pThis->stringData));
}


static CSC_PCVOID CSCMETHOD CSC_AStringIBaseInterfaceGetInterface(_In_ CONST CSC_IBaseInterface* CONST pThis, _In_ CONST EBaseInterfaceType interfaceType)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)pThis;

    if (!pAString || CSC_AStringIsValid(pAString, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS)
    {
        return (CSC_PCVOID)NULL;
    }

    switch (interfaceType)
    {
        case csc_bit_IContainer:
        {
            return (CSC_PCVOID)&pAString->containerInterface;
        }

        case csc_bit_IIterable:
        {
            return (CSC_PCVOID)&pAString->iterableInterface;
        }

        default:
        {
            return (CSC_PCVOID)NULL;
        }
    }

    return (CSC_PCVOID)NULL;
}


static CSC_AString* CSCMETHOD CSC_AStringIContainerGetObjectPointer(_In_ CONST CSC_IContainer* CONST pThis)
{
    if (!pThis || pThis->pIContainerVirtualTable != &g_aStringVirtualTable.containerInterfaceVTable)
    {
        return (CSC_AString*)NULL;
    }
    else
    {
        return (CSC_AString*)((CONST CSC_BYTE* CONST)pThis - CSC_OFFSETOF(CSC_AString, containerInterface));
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerInitialize(_Inout_ CONST CSC_PVOID pMemoryBaseAddress, _In_ CONST CSC_SIZE_T elementSize, _In_ CONST CSC_IAllocator* CONST pIAllocator)
{
    if (!pMemoryBaseAddress || elementSize != (CSC_SIZE_T)sizeof(CSC_CHAR) || !pIAllocator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInitialize((CSC_AString* CONST)pMemoryBaseAddress, pIAllocator);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerErase(_Inout_ CSC_IContainer* CONST pThis)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringErase(pAString);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerDestroy(_Inout_ CSC_IContainer* CONST pThis)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringDestroy(pAString);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerCopy(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_IContainer* CONST pSrc)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);
    CONST CSC_AString* CONST pSrcAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pSrc);

    if (!pAString || !pSrcAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringCopy(pAString, pSrcAString);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerMove(_Inout_ CSC_IContainer* CONST pThis, _Inout_ CSC_IContainer* CONST pSrc)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);
    CSC_AString* CONST pSrcAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pSrc);

    if (!pAString || !pSrcAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringMove(pAString, pSrcAString);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerInsertRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_PCVOID pElements)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringInsertSequence(pAString, insertIndex, numOfElements, (CONST CSC_CHAR* CONST)pElements);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerRemoveRange(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringRemoveRange(pAString, removeIndex, numOfElements);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerSwapValues(_Inout_ CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T secondIndex)
{
    CSC_CHAR buffer;
    CSC_CHAR* pFirstElement;
    CSC_CHAR* pSecondElement;
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    pFirstElement = CSC_AStringAccessElement(pAString, firstIndex);
    pSecondElement = CSC_AStringAccessElement(pAString, secondIndex);

    if (!pFirstElement || !pSecondElement)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (firstIndex != secondIndex)
        {
            buffer = *pFirstElement;
            *pFirstElement = *pSecondElement;
            *pSecondElement = buffer;
        }

        return CSC_STATUS_SUCCESS;
    }
}

static CSC_PVOID CSCMETHOD CSC_AStringIContainerAccessElement(_In_ CONST CSC_IContainer* CONST pThis, _In_ CONST CSC_SIZE_T index)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)CSC_AStringAccessElement(pAString, index);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerIsValid(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringIsValid(pAString, (CSC_BOOLEAN)FALSE);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerIsEmpty(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_AStringIsEmpty(pAString);
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIContainerIsElementContainer(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }
}

static CSC_SIZE_T CSCMETHOD CSC_AStringIContainerGetSize(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_CONTAINER_INVALID_LENGTH;
    }
    else
    {
        return CSC_AStringGetLength(pAString);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_AStringIContainerGetElementSize(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_SIZE_T)0;
    }
    else
    {
        return (CSC_SIZE_T)sizeof(CSC_CHAR);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_AStringIContainerGetMaxElements(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_CONTAINER_INVALID_LENGTH;
    }
    else
    {
        return CSC_AStringGetMaxLength(pAString);
    }
}

static CSC_IAllocator* CSCMETHOD CSC_AStringIContainerGetIAllocator(_In_ CONST CSC_IContainer* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIContainerGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_IAllocator*)NULL;
    }
    else
    {
        return CSC_AStringGetIAllocator(pAString);
    }
}

static CONST CSC_IContainerVirtualTable* CSCMETHOD CSC_AStringIContainerGetNestedContainerVTable(_In_ CONST CSC_IContainer* CONST pThis)
{
    return (CONST CSC_IContainerVirtualTable*)NULL;
}


static CSC_AString* CSCMETHOD CSC_AStringIIterableGetObjectPointer(_In_ CONST CSC_IIterable* CONST pThis)
{
    if (!pThis || pThis->pIIterableVirtualTable != &g_aStringVirtualTable.iterableInterfaceVTable)
    {
        return (CSC_AString*)NULL;
    }
    else
    {
        return (CSC_AString*)((CONST CSC_BYTE* CONST)pThis - CSC_OFFSETOF(CSC_AString, iterableInterface));
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIIterableRegisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pIIterator || CSC_AStringIsValid(pAString, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }

    if (pAString->pIIterator)
    {
        return CSC_STATUS_GENERAL_FAILURE;
    }
    else
    {
        pAString->pIIterator = (CSC_IIterator*)pIIterator;
        return CSC_STATUS_SUCCESS;
    }
}

static CSC_STATUS CSCMETHOD CSC_AStringIIterableUnregisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator)
{
    CSC_AString* CONST pAString = (CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (CSC_AStringIsValid(pAString, (CSC_BOOLEAN)FALSE) != CSC_STATUS_SUCCESS || !pAString->pIIterator || pAString->pIIterator != pIIterator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        pAString->pIIterator = (CSC_IIterator*)NULL;
        return CSC_STATUS_SUCCESS;
    }
}

static CSC_PVOID CSCMETHOD CSC_AStringIIterableFirstElement(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)CSC_AStringAccessElement(pAString, (CSC_SIZE_T)0);
    }
}

static CSC_PVOID CSCMETHOD CSC_AStringIIterableNextElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString || currentIndex == CSC_CONTAINER_INVALID_INDEX)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)CSC_AStringAccessElement(pAString, currentIndex + (CSC_SIZE_T)1);
    }
}

static CSC_PVOID CSCMETHOD CSC_AStringIIterableLastElement(_In_ CONST CSC_IIterable* CONST pThis)
{
    CSC_SIZE_T length;
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_PVOID)NULL;
    }

    length = CSC_AStringGetLength(pAString);

    if (length == CSC_STRING_INVALID_LENGTH || !length)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)CSC_AStringAccessElement(pAString, length - (CSC_SIZE_T)1);
    }
}

static CSC_PVOID CSCMETHOD CSC_AStringIIterablePreviousElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString || !currentIndex)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)CSC_AStringAccessElement(pAString, currentIndex - (CSC_SIZE_T)1);
    }
}

static CSC_PVOID CSCMETHOD CSC_AStringIIterableGetElementAt(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T index, _In_opt_ CONST CSC_SIZE_T currentIndex, _In_opt_ CONST CSC_PCVOID pCurrentElement)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return (CSC_PVOID)CSC_AStringAccessElement(pAString, index);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_AStringIIterableGetElementCount(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString)
    {
        return CSC_CONTAINER_INVALID_LENGTH;
    }
    else
    {
        return CSC_AStringGetLength(pAString);
    }
}

static CSC_SIZE_T CSCMETHOD CSC_AStringIIterableGetElementSize(_In_ CONST CSC_IIterable* CONST pThis)
{
    CONST CSC_AString* CONST pAString = (CONST CSC_AString* CONST)CSC_AStringIIterableGetObjectPointer(pThis);

    if (!pAString)
    {
        return (CSC_SIZE_T)0;
    }
    else
    {
        return (CSC_SIZE_T)sizeof(CSC_CHAR);
    }
}


CONST CSC_IContainerVirtualTable* CSCAPI CSC_AStringGetIContainerVTable()
{
    return &g_aStringVirtualTable.containerInterfaceVTable;
}
