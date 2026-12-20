#ifndef CSC_WIDE_STRING
#define CSC_WIDE_STRING

#ifdef __cplusplus
extern "C" {
#endif

/*
Description:
    
*/

#ifndef CSC_FLAT_INCLUDE
/* Include the DynamicArray type as it's used as a member of AString and provides the other necessary includes. */
#include "../DynamicArray/DynamicArray.h"
#else
#include "DynamicArray.h"
#endif

/* Definition of WString type. */
typedef struct S_CSC_WString
{
    CSC_IBaseInterface baseInterface;
    CSC_IContainer containerInterface;
    CSC_IIterable iterableInterface;
    CSC_IIterator* pIIterator;
    CSC_DynamicArray stringData;
    CSC_DynamicArray indexData;
} CSC_WString;

#ifdef __cplusplus
}
#endif

#endif
