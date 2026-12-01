#ifndef CSC_ANSI_STRING
#define CSC_ANSI_STRING

#ifdef __cplusplus
extern "C" {
#endif

/*
Description:
    
*/

/* ... */
#include "../DynamicArray/DynamicArray.h"

/* Definition of AString type. */
typedef struct S_CSC_AString 
{
    CSC_IBaseInterface baseInterface;
    CSC_IContainer containerInterface;
    CSC_IIterable iterableInterface;
    CSC_IIterator* pIIterator;
    CSC_DynamicArray stringData;
    CSC_SIZE_T cachedLength;
} CSC_AString;

CSC_STATUS CSCMETHOD CSC_AStringInitialize(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator);
CSC_STATUS CSCMETHOD CSC_AStringInitializeSequence(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator);
CSC_STATUS CSCMETHOD CSC_AStringInitializeCString(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_IAllocator* CONST pIAllocator);
CSC_STATUS CSCMETHOD CSC_AStringInitializeCopy(_When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_IAllocator* CONST pIAllocator);

CSC_STATUS CSCMETHOD CSC_AStringReserve(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements);
CSC_STATUS CSCMETHOD CSC_AStringShrinkToFit(_Inout_ CSC_AString* CONST pThis);
CSC_STATUS CSCMETHOD CSC_AStringRepair(_Inout_ CSC_AString* CONST pThis);

CSC_STATUS CSCMETHOD CSC_AStringDestroy(_Inout_ CSC_AString* CONST pThis);
CSC_STATUS CSCMETHOD CSC_AStringErase(_Inout_ CSC_AString* CONST pThis);

CSC_STATUS CSCMETHOD CSC_AStringPrepareForIndexing(_Inout_ CSC_AString* CONST pThis);
CSC_CHAR* CSCMETHOD CSC_AStringAccessElement(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T index);
CSC_CHAR* CSCMETHOD CSC_AStringLazyAccessElement(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T index);

CSC_STATUS CSCMETHOD CSC_AStringAssignSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
//CSC_STATUS CSCMETHOD CSC_AStringLazyAssignSequence(CSC_AString* CONST pThis, CONST CSC_SIZE_T numOfElements, CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringAssignCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringCopy(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);
CSC_STATUS CSCMETHOD CSC_AStringMove(_Inout_ CSC_AString* CONST pThis, _Inout_ CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringFill(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR value);
CSC_STATUS CSCMETHOD CSC_AStringFillRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR value);
//CSC_STATUS CSCMETHOD CSC_AStringLazyFillRange(CSC_AString* CONST pThis, CONST CSC_SIZE_T firstIndex, CONST CSC_SIZE_T lastIndex, CONST CSC_CHAR value);

CSC_STATUS CSCMETHOD CSC_AStringReplaceSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
//CSC_STATUS CSCMETHOD CSC_AStringLazyReplaceSequence(CSC_AString* CONST pThis, CONST CSC_SIZE_T replaceIndex, CONST CSC_SIZE_T numOfElements, CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringReplaceCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringReplaceString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringInsertSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
//CSC_STATUS CSCMETHOD CSC_AStringLazyInsertSequence(CSC_AString* CONST pThis, CONST CSC_SIZE_T insertIndex, CONST CSC_SIZE_T numOfElements, CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringInsertCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringInsertString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringAppendSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
//CSC_STATUS CSCMETHOD CSC_AStringLazyAppendSequence(CSC_AString* CONST pThis, CONST CSC_SIZE_T numOfElements, CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringAppendCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringAppendString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringPrependSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
//CSC_STATUS CSCMETHOD CSC_AStringLazyPrependSequence(CSC_AString* CONST pThis, CONST CSC_SIZE_T numOfElements, CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringPrependCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringPrependString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstring(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex);
CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstringRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements);
CSC_STATUS CSCMETHOD CSC_AStringRemove(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex);
CSC_STATUS CSCMETHOD CSC_AStringRemoveRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements);

CSC_STATUS CSCMETHOD CSC_AStringReverse(_Inout_ CSC_AString* CONST pThis);

CSC_SIZE_T CSCMETHOD CSC_AStringFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
CSC_SIZE_T CSCMETHOD CSC_AStringFindCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_SIZE_T CSCMETHOD CSC_AStringFindString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
CSC_SIZE_T CSCMETHOD CSC_AStringRFindCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_SIZE_T CSCMETHOD CSC_AStringRFindString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringContainsSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringContainsCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringContainsString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringStartsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringStartsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringStartsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringEndsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
CSC_STATUS CSCMETHOD CSC_AStringEndsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
CSC_STATUS CSCMETHOD CSC_AStringEndsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

CSC_STATUS CSCMETHOD CSC_AStringCompareSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN strict);
CSC_STATUS CSCMETHOD CSC_AStringCompareCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_BOOLEAN strict);
CSC_STATUS CSCMETHOD CSC_AStringCompareString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_BOOLEAN strict);

CSC_CHAR* CSCMETHOD CSC_AStringGetData(_In_ CONST CSC_AString* CONST pThis);

CSC_STATUS CSCMETHOD CSC_AStringIsEmpty(_In_ CONST CSC_AString* CONST pThis);
CSC_STATUS CSCMETHOD CSC_AStringIsValid(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_BOOLEAN checkLength);

CSC_SIZE_T CSCMETHOD CSC_AStringGetLength(_In_ CONST CSC_AString* CONST pThis);
CSC_SIZE_T CSCMETHOD CSC_AStringGetCapacity(_In_ CONST CSC_AString* CONST pThis);
CSC_SIZE_T CSCMETHOD CSC_AStringGetMaxLength(_In_ CONST CSC_AString* CONST pThis);
CSC_PVOID CSCMETHOD CSC_AStringGetAllocator(_In_ CONST CSC_AString* CONST pThis);

#ifdef __cplusplus
};
#endif

#endif
