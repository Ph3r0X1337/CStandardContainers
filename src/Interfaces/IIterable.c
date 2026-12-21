#include "IIterable.h"

CONST CSC_IIterableVirtualTable* CSC_IIterableGetVTable(_In_ CONST CSC_IIterable* CONST pThis)
{
    return (pThis) ? pThis->pIIterableVirtualTable : (CONST CSC_IIterableVirtualTable*)NULL;
}

CSC_STATUS CSCMETHOD CSC_IIterableRegisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator)
{
    if (!pIIterator || !pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pRegisterIterator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pRegisterIterator(pThis, pIIterator);
    }
}

CSC_STATUS CSCMETHOD CSC_IIterableUnregisterIterator(_Inout_ CSC_IIterable* CONST pThis, _In_ CONST CSC_IIterator* CONST pIIterator)
{
    if (!pIIterator || !pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pUnregisterIterator)
    {
        return CSC_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pUnregisterIterator(pThis, pIIterator);
    }
}


CSC_PVOID CSCMETHOD CSC_IIterableFirstElement(_In_ CONST CSC_IIterable* CONST pThis)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pFirstElement)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pFirstElement(pThis);
    }
}

CSC_PVOID CSCMETHOD CSC_IIterableNextElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pNextElement)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pNextElement(pThis, currentIndex, pCurrentElement);
    }
}

CSC_PVOID CSCMETHOD CSC_IIterableLastElement(_In_ CONST CSC_IIterable* CONST pThis)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pLastElement)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pLastElement(pThis);
    }
}

CSC_PVOID CSCMETHOD CSC_IIterablePreviousElement(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T currentIndex, _In_ CONST CSC_PCVOID pCurrentElement)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pPreviousElement)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pPreviousElement(pThis, currentIndex, pCurrentElement);
    }
}


CSC_PVOID CSCMETHOD CSC_IIterableGetElementAt(_In_ CONST CSC_IIterable* CONST pThis, _In_ CONST CSC_SIZE_T index, _In_opt_ CONST CSC_SIZE_T currentIndex, _In_opt_ CONST CSC_PCVOID pCurrentElement)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pGetElementAt)
    {
        return (CSC_PVOID)NULL;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pGetElementAt(pThis, index, currentIndex, pCurrentElement);
    }
}

CSC_SIZE_T CSCMETHOD CSC_IIterableGetElementCount(_In_ CONST CSC_IIterable* CONST pThis)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pGetElementCount)
    {
        return CSC_ITERATOR_INVALID_LENGTH;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pGetElementCount(pThis);
    }
}

CSC_SIZE_T CSCMETHOD CSC_IIterableGetElementSize(_In_ CONST CSC_IIterable* CONST pThis)
{
    if (!pThis || !pThis->pIIterableVirtualTable || !pThis->pIIterableVirtualTable->pGetElementSize)
    {
        return (CSC_SIZE_T)0;
    }
    else
    {
        return pThis->pIIterableVirtualTable->pGetElementSize(pThis);
    }
}
