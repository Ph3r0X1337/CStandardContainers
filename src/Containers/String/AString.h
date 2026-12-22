#ifndef CSC_ANSI_STRING
#define CSC_ANSI_STRING

#ifdef __cplusplus
extern "C" {
#endif

/*
Description:

The AString is a fixed-type container using the DynamicArray as its underlying container type to store ANSI characters (CSC_CHAR) sequentially in memory.
Functionality-wise, the AString is similar to the std::string implementation of the C++ standard library.
This container does not support container nesting, as the elements are of a fixed type (CSC_CHAR), which is a POD type.
AString is a specialized wrapper around the DynamicArray type, which provides additional functionality to manipulate the contents of the container as a string.

In general, canonic ANSI strings utilize 7-bit ASCII characters, which are represented by the CSC_CHAR type in the CSC library.
As the container uses CSC_CHAR to represent individual characters, it is possible to store extended ASCII characters, which are represented by 8-bit values.
However, it is important to note that only canonical ASCII characters are supported for AString to WString and WString to AString conversions, 
as the conversion methods are designed to work with canonical ASCII characters only, due to the high effort that would be required to support Unicode or extended ASCII conversions.

Through the plethora of methods the user can dynamically modify the contents of the AString according to his needs:
- Using Assign / Copy / Move operations to replace the contents of the AString with new contents
- Using Fill / Replace operations to modify the contents of the AString instance with new contents without affecting the backing memory allocation
- Using Insert / Append / Prepend operations to add new contents to the AString instance
- Using Insert(U)Int / Append(U)Int / Prepend(U)Int operations to perform integer to string conversion and add the result to the AString instance, providing additional formatting options
- Using Erase / Remove / ReduceToSubstring operations to remove contents from the AString instance
- Custom logic based on other operations

Through another set of methods the user can query information about the AString instance:
- Using Find / Contains / StartsWith / EndsWith operations to query the contents of the AString instance for specific contents
- Using Compare operations to compare the contents of the AString instance with other string contents
- Using a variety of Get operations to query non-content related information about the AString instance, such as size, capacity, interfaces, etc.

To instantiate an instance of AString, you must call one of the AStringInitialize* methods.
Using the initialization methods requires passing a zeroed-out instance of the AString type, which will be initialized by the initialization methods.
A failure to do so might work but is considered undefined behaviour by the C standard, hence it is not recommended to do so.

Once done using an instance of the AString type, the AStringDestroy method should be used to invoke destruction of the object.
Keep in mind that invoking this method will destroy the AString object, hence you must call one of the AStringInitialize* methods to use it again.

Several methods of the AString type allow element data in different formats to be passed, the different formats are as follows:
Character sequence: A pointer to a sequence of characters not containing any null terminators, the number of characters in the sequence is provided as a parameter.
Sequences do not need to be null terminated, due to the fact that their length is already known.
It is important to note that an empty sequence is a valid sequence interpreted as an empty string, hence when passing a sequence of zero length, the pointer can be a null pointer.
C-style string: A pointer to a null terminated array of characters, the length of the string is determined by searching for the null terminator.
AString instance: A pointer to another AString instance, which holds the contents to be used as well as the length information for the stored contents.

To support C style string semantics, the AString type always keeps a null terminator at the end of the string, which is not counted towards the size of the string.
Hence the size of the string is always one less than the size of the underlying DynamicArray instance, 
and while this hidden character is always a valid element of the underlying DynamicArray instance, it is not accessible through the AString interface.
In general, the null terminator is not considered to be a valid element of AString, hence AString's methods will not allow the insertion of null terminators into the string, 
as this would break the length and IIterator semantics of AString, the same goes for AString's methods not allowing the removal of the hidden null terminator at the back.
If an additional null terminator is ever inserted or the hidden null terminator is ever removed, the *Repair method allows fixing the string to restore it to a valid state.
Calling methods that completely replace the contents of the string (e.g. Assign, Copy, Move) will also restore the string to a valid state, but unlike *Repair, they cannot save any existing data.
AString's methods will tolerate an already inserted additional null terminator to some degree, but it is not recommended to do so.

The AString type itself implements the IBaseInterface, the IContainer interface and the IIterable interface.
The IBaseInterface must be implemented by the type as this is the foundation of the runtime-polymorphism built by the CSC library.
Through the IContainer interface AString exposes all the generic functionality defined by IContainer,
which makes it possible to use AString instances as generic containers to implement generic logic.
Compared to other container types, the AString type is a fixed-type container, hence the IContainer interface is more limited as with other container types.
A similar principle applies to the IIterable interface exposed by AString, it allows a type which properly implements the IIterator interface,
to access any AString instance as a generic IIterable instance, which allows iteration over the elements without the need to understand the type of the IIterable object.

Due to the just described behaviour, a valid AString instance always has a backing DynamicArray instance with a size of at least 1, which is the hidden null terminator.
It is generally discouraged to use the underlying DynamicArray instance directly, which is why AString's interface does not expose the underlying DynamicArray instance, 
but rather provides a set of methods to manipulate the string contents or extract the underlying DynamicArray instance as a copy through the *GetSequenceData method.
As the *GetSequenceData method returns a copy of the underlying DynamicArray instance, it also has the hidden null terminator at the back, 
which is a valid element of the copied DynamicArray instance.

For utilization of iterators with AString you have to keep in mind that the container only has a mounting point for a single IIterator instance,
which gets notified by the AString instance of any container mutation.
However, as the iteration metadata is held by the iterator objects, it is possible to use multiple iterators by decoupling the logic through a composite iterator,
which can act as a proxy for multiple iterators attached to it.
    
At this point it is important to mention, that the focus of the CSC library are safe, deterministic operations acting upon transactional semantics.
Hence you can rely on this principle: If a method applied to an object fails, the object state either hasn't changed,
or any temporary changes were rolled back to the previous valid state (practically the same behaviour).
Due to this nature of the library, performance wasn't the top priority in some places, as the characteristics above were favoured.
Even though the focus are safe, deterministic operations with transactional semantics, AString itself is not safe to use in a multithreaded environment.
For such cases it is recommended to either use synchronization primitives to serialize the access to AString instances,
or create a type which wraps the AString type and implements a synchronization primitive to serialize access to the container.

Be aware of dangling pointers due to operations on the container that cause reallocations, pointers to prior elements will become dangling pointers.
Hence always make sure to keep track of the operations that you are performing and use the *AccessElement method to update pointers if necessary.
*/

#ifndef CSC_FLAT_INCLUDE
/* Include the DynamicArray type as it's used as a member of AString and provides the other necessary includes. */
#include "../DynamicArray/DynamicArray.h"
#else
#include "DynamicArray.h"
#endif

/* Definition of AString type. */
typedef struct S_CSC_AString
{
    CSC_IBaseInterface baseInterface;
    CSC_IContainer containerInterface;
    CSC_IIterable iterableInterface;
    CSC_IIterator* pIIterator;
    CSC_DynamicArray stringData;
} CSC_AString;

/* Definition of the constants used to control formatting */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* For signed integers the hex_digits or binary_digits flag will result in the unsigned bit representation of the integer value being used. */
/* If the flags for prefixes are being used, the corresponding prefix (including a sign for signed integers) will be counted towards the width of the generated sequence and is not counted as part of padding. */
/* The sign for signed integers is an unconditional prefix that will be used if no other number format (hex_digits or binary_digits) is specified, positive numbers will not have a sign prefix. */
/* Conditional prefixes always use lowercase letters (e.g. 0x, 0b), this behaviour is not affected by flags like hex_uppercase, these only affect the digits themselves. */
/* Padding flags can be utilized by methods such as *InsertInt together with the minimum width to control the alignment and padding of the generated sequence. */
/* If the minimum width provided as parameter to a method is smaller or equal than the width of the generated sequence, no padding is used. */
/* Otherwise, padding characters are added to achieve the minimum width, respecting the alignment specified by the flags, right alignment (default) will insert the padding characters on the left. */
/* Left alignment will insert the padding characters on the right, left alignment is not combinable with zero padding. */
/* Zero padding will insert the padding characters between the prefix (if any, including sign for signed integers) and the digits. */
/* Default padding will use spaces which will be inserted on the left or the right of the generated sequence (including the prefix) depending on the alignment. */
/* Look below to get more information on the available format flags and their usage. */
typedef CSC_SIZE_T CSC_AStringFormatFlags;

#define CSC_AFF_NONE (CSC_AStringFormatFlags)0x0
#define CSC_AFF_HEX_DIGITS (CSC_AStringFormatFlags)(1 << 0)     /* Not combinable with CSC_AFF_BINARY_DIGITS */
#define CSC_AFF_HEX_PREFIX (CSC_AStringFormatFlags)(1 << 1)     /* Only allowed with CSC_AFF_HEX_DIGITS */
#define CSC_AFF_HEX_UPPERCASE (CSC_AStringFormatFlags)(1 << 2)  /* Only allowed with CSC_AFF_HEX_DIGITS */
#define CSC_AFF_BINARY_DIGITS (CSC_AStringFormatFlags)(1 << 3)  /* Not combinable with CSC_AFF_HEX_DIGITS */
#define CSC_AFF_BINARY_PREFIX (CSC_AStringFormatFlags)(1 << 4)  /* Only allowed with CSC_AFF_BINARY_DIGITS */
#define CSC_AFF_LEFT_ALIGN (CSC_AStringFormatFlags)(1 << 5)
#define CSC_AFF_ZERO_PADDING (CSC_AStringFormatFlags)(1 << 6)   /* Not combinable with CSC_AFF_LEFT_ALIGN */

/* Basic initialization method, instantiating an AString instance holding an empty string. */
/* It is mandatory to pass a zeroed-out instance of the AString type, which will be initialized by the method. */
/* Invoking an initialization method on an already initialized instance will fail. */
/* The method will setup the internal metadata of the AString instance, as well as the underlying DynamicArray holding the empty string. */
/* Hence this will also result in a memory allocation for the underlying DynamicArray, which stores the string's characters. */
CSC_STATUS CSCMETHOD CSC_AStringInitialize(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_IAllocator* CONST pIAllocator);
/* Initialization method, which instantiates an AString instance through the use of a character sequence specifying the initial contents of the string to be held by the instance. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
/* It is mandatory to pass a zeroed-out instance of the AString type, which will be initialized by the method. */
CSC_STATUS CSCMETHOD CSC_AStringInitializeSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_IAllocator* CONST pIAllocator);
/* Initialization method, which instantiates an AString instance through the use of a C-style string by passing a pointer to a null terminated array of characters. */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
/* It is mandatory to pass a zeroed-out instance of the AString type, which will be initialized by the method. */
CSC_STATUS CSCMETHOD CSC_AStringInitializeCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_IAllocator* CONST pIAllocator);
/* Initialization method, which instantiates an AString instance through the use of another AString instance holding the contents the instance will be initialized with. */
/* It is mandatory to pass a zeroed-out instance of the AString type, which will be initialized by the method. */
CSC_STATUS CSCMETHOD CSC_AStringInitializeCopy(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_IAllocator* CONST pIAllocator);

/* Method used to reserve space for numOfElements amount of characters (excluding the hidden null terminator), allowing to increase element capacity of the AString instance without affecting element count. */
/* The behaviour is optimal for reserving space for characters when the future element count is either already known or can be roughly estimated. */
/* This allows a big performance optimization by preventing multiple upcoming allocations due to append operations or insertions. */
/* Reserve is only able to expand the capacity, if the calculated capacity is smaller or the same as the current capacity, the method will practically result in a no-op. */
CSC_STATUS CSCMETHOD CSC_AStringReserve(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements);
/* Method used to shrink the element capacity to the minimal value possible for the current element count of the AString instance, resulting in a lower memory footprint. */
CSC_STATUS CSCMETHOD CSC_AStringShrinkToFit(_Inout_ CSC_AString* CONST pThis);
/* Method used to repair an AString, which is applicable when the underlying data is corrupted or inconsistent. */
/* Repairing the instance is possible if: */
/* - The maximum string length was exceeded (data out of bounds) => Results in the instance holding an empty string */
/* - The underlying DynamicArray instance is not holding any elements (hidden null terminator missing) => Results in the instance holding an empty string */
/* - The string is holding an additional null terminator (inserted null terminator) => Results in the string being contracted to the first occurrence of a null terminator */
/* - The string is missing the hidden null terminator (removed null terminator) => Results in the string being appended with a null terminator */
CSC_STATUS CSCMETHOD CSC_AStringRepair(_Inout_ CSC_AString* CONST pThis);

/* Destructor method for the AString type. */
/* The method first destroys the underlying DynamicArray instance holding the string data and finally destroys the AString instance itself. */
/* After successful destruction the instance is zeroed out and can be safely reused, destruction will fail when used on uninitialized or already destroyed objects. */
CSC_STATUS CSCMETHOD CSC_AStringDestroy(_Inout_ CSC_AString* CONST pThis);
/* Method used to replace the instance's contents with an empty string. */
CSC_STATUS CSCMETHOD CSC_AStringErase(_Inout_ CSC_AString* CONST pThis);

/* Method used to access a character of the AString at the given index. */
/* If the index is out of bounds, the method returns a null pointer. */
/* Otherwise, the address of the element is returned as character pointer of type CSC_CHAR. */
/* The returned pointer can also be used as a C-style string representing the substring from the given index to the end of the string, as well as a generic pointer to an array of CSC_CHAR. */
CSC_CHAR* CSCMETHOD CSC_AStringAccessElement(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T index);

/* Method used to replace the instance's contents with a sequence of characters. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
CSC_STATUS CSCMETHOD CSC_AStringAssignSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to replace the instance's contents with a C-style string by passing a pointer to a null terminated array of characters. */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
CSC_STATUS CSCMETHOD CSC_AStringAssignCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to assign a copy of another AString instance to the current instance, which replaces the current contents of the current AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringCopy(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);
/* Method used to move the string data from another AString instance to the current instance. */
/* The string data of the other AString instance will be replaced with an empty string. */
CSC_STATUS CSCMETHOD CSC_AStringMove(_Inout_ CSC_AString* CONST pThis, _Inout_ CSC_AString* CONST pSrc);

/* Method used to replace the contents of the AString instance to numOfElements amount of characters, all of them being set to the provided character value. */
CSC_STATUS CSCMETHOD CSC_AStringFill(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR value);
/* Method used to set a sequential range of characters in the AString instance to the provided character value. */
/* If the specified range goes out of bounds, the method will fail. */
CSC_STATUS CSCMETHOD CSC_AStringFillRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR value);

/* Method used to replace a sequential range of characters in the AString instance with the values of the provided sequence of characters. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
/* If the specified range goes out of bounds, the method will fail. */
CSC_STATUS CSCMETHOD CSC_AStringReplaceSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to replace a sequential range of characters in the AString instance with the values of the characters of a provided C-style string by passing a pointer to a null terminated array of characters. */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
/* If the range specified by the length of the provided C-style string goes out of bounds, the method will fail. */
CSC_STATUS CSCMETHOD CSC_AStringReplaceCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to replace a sequential range of characters in the current AString instance with the values of the characters of another AString instance. */
/* If the range specified by the length of the string held by the other AString instance goes out of bounds, the method will fail. */
CSC_STATUS CSCMETHOD CSC_AStringReplaceString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T replaceIndex, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to insert a provided sequence of characters into the string held by the AString instance at the given index. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
/* Supplying an index out of bounds results in a failure, however an index equal to the element count is also valid, which leads to insertion at the back of the string held by the AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringInsertSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to insert a provided C-style string into the string held by the AString instance at the given index. */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
/* Supplying an index out of bounds results in a failure, however an index equal to the element count is also valid, which leads to insertion at the back of the string held by the AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringInsertCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to insert the characters of the string held by another AString instance into the string held by the current AString instance at the given index. */
/* Supplying an index out of bounds results in a failure, however an index equal to the element count is also valid, which leads to insertion at the back of the string held by the AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringInsertString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to insert a provided sequence of characters at the back of the string held by the AString instance. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
CSC_STATUS CSCMETHOD CSC_AStringAppendSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to insert a provided C-style string at the back of the string held by the AString instance. */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
CSC_STATUS CSCMETHOD CSC_AStringAppendCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to insert the characters of the string held by another AString instance at the back of the string held by the current AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringAppendString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to insert a provided sequence of characters at the front of the string held by the AString instance. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
CSC_STATUS CSCMETHOD CSC_AStringPrependSequence(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to insert a provided C-style string at the front of the string held by the AString instance. */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
CSC_STATUS CSCMETHOD CSC_AStringPrependCString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to insert the characters of the string held by another AString instance at the front of the string held by the current AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringPrependString(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to convert an integer of type CSC_INT to a character sequence while respecting the provided format flags, and insert this sequence into the string held by the AString instance at the given index. */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* The minimum width parameter can be used to specify the minimum width of the resulting string representation of the integer value, which can be used in conjunction with the format flags to achieve the desired formatting. */
/* The length of padding characters is determined by the minimum width and the width of the generated sequence, when the minimum width is smaller or equal to the width of the generated sequence, no padding is used. */
/* Refer to the AStringFormatFlags documentation for more information on the available format flags, invalid format flags being supplied will result in a failure. */
/* Supplying an index out of bounds results in a failure, however an index equal to the element count is also valid, which leads to insertion at the back of the string held by the AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringInsertInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_INT value);
/* Method used to convert an integer of type CSC_UINT to a character sequence while respecting the provided format flags, and insert this sequence into the string held by the AString instance at the given index. */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* The minimum width parameter can be used to specify the minimum width of the resulting string representation of the integer value, which can be used in conjunction with the format flags to achieve the desired formatting. */
/* The length of padding characters is determined by the minimum width and the width of the generated sequence, when the minimum width is smaller or equal to the width of the generated sequence, no padding is used. */
/* Refer to the AStringFormatFlags documentation for more information on the available format flags, invalid format flags being supplied will result in a failure. */
/* Supplying an index out of bounds results in a failure, however an index equal to the element count is also valid, which leads to insertion at the back of the string held by the AString instance. */
CSC_STATUS CSCMETHOD CSC_AStringInsertUInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T insertIndex, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_UINT value);

/* Method used to convert an integer of type CSC_INT to a character sequence while respecting the provided format flags, and append this sequence to the string held by the AString instance. */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* The minimum width parameter can be used to specify the minimum width of the resulting string representation of the integer value, which can be used in conjunction with the format flags to achieve the desired formatting. */
/* The length of padding characters is determined by the minimum width and the width of the generated sequence, when the minimum width is smaller or equal to the width of the generated sequence, no padding is used. */
/* Refer to the AStringFormatFlags documentation for more information on the available format flags, invalid format flags being supplied will result in a failure. */
CSC_STATUS CSCMETHOD CSC_AStringAppendInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_INT value);
/* Method used to convert an integer of type CSC_UINT to a character sequence while respecting the provided format flags, and append this sequence to the string held by the AString instance. */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* The minimum width parameter can be used to specify the minimum width of the resulting string representation of the integer value, which can be used in conjunction with the format flags to achieve the desired formatting. */
/* The length of padding characters is determined by the minimum width and the width of the generated sequence, when the minimum width is smaller or equal to the width of the generated sequence, no padding is used. */
/* Refer to the AStringFormatFlags documentation for more information on the available format flags, invalid format flags being supplied will result in a failure. */
CSC_STATUS CSCMETHOD CSC_AStringAppendUInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_UINT value);

/* Method used to convert an integer of type CSC_INT to a character sequence while respecting the provided format flags, and prepend this sequence to the string held by the AString instance. */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* The minimum width parameter can be used to specify the minimum width of the resulting string representation of the integer value, which can be used in conjunction with the format flags to achieve the desired formatting. */
/* The length of padding characters is determined by the minimum width and the width of the generated sequence, when the minimum width is smaller or equal to the width of the generated sequence, no padding is used. */
/* Refer to the AStringFormatFlags documentation for more information on the available format flags, invalid format flags being supplied will result in a failure. */
CSC_STATUS CSCMETHOD CSC_AStringPrependInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_INT value);
/* Method used to convert an integer of type CSC_UINT to a character sequence while respecting the provided format flags, and prepend this sequence to the string held by the AString instance. */
/* The format flags can be used to present different string representations of the integer value, while also providing the option of introducing padding, alignment, and other formatting options. */
/* The minimum width parameter can be used to specify the minimum width of the resulting string representation of the integer value, which can be used in conjunction with the format flags to achieve the desired formatting. */
/* The length of padding characters is determined by the minimum width and the width of the generated sequence, when the minimum width is smaller or equal to the width of the generated sequence, no padding is used. */
/* Refer to the AStringFormatFlags documentation for more information on the available format flags, invalid format flags being supplied will result in a failure. */
CSC_STATUS CSCMETHOD CSC_AStringPrependUInt(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T minimumWidth, _In_ CONST CSC_AStringFormatFlags formatFlags, _In_ CONST CSC_UINT value);

/* Method used to reduce the string held by the AString instance to a substring specified by the first and last index (inclusive). */
/* If one of the specified indices goes out of bounds, the method will fail. */
CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstring(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex);
/* Method used to reduce the string held by the AString instance to a substring specified by an amount of numOfElements characters starting with the given index. */
/* If the specified range goes out of bounds, the method will fail. If numOfElements is zero and the firstIndex is within bounds, the method will succeed and result in an empty string. */
CSC_STATUS CSCMETHOD CSC_AStringReduceToSubstringRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T numOfElements);
/* Method used to remove a sequential range of characters from the string held by the AString instance, specified by the first and last index (inclusive). */
/* If one of the specified indices goes out of bounds, the method will fail. */
CSC_STATUS CSCMETHOD CSC_AStringRemove(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T firstIndex, _In_ CONST CSC_SIZE_T lastIndex);
/* Method used to remove a sequential range of characters from the string held by the AString instance, specified by an amount of numOfElements characters starting with the given index. */
/* If the specified range goes out of bounds, the method will fail. If numOfElements is zero and the removeIndex is within bounds, the method will succeed and result in a no-op. */
CSC_STATUS CSCMETHOD CSC_AStringRemoveRange(_Inout_ CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T removeIndex, _In_ CONST CSC_SIZE_T numOfElements);

/* Method used to reverse the order of characters of the string held by the given AString instance. */
/* Calling this method will cause a reallocation to happen, hence the instance's capacity might be affected and pointers to previous elements might become dangling pointers. */
/* When calling the method on an empty instance or an instance with one element, this will result in a no-op with return value CSC_STATUS_SUCCESS. */
/* When the supplied instance is invalid, the return value will be CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringReverse(_Inout_ CSC_AString* CONST pThis);

/* Method used to find the first occurrence of a sequence of characters in the string held by the AString instance. */
/* The method returns the index of the character in the string, where the sequence starts, or CSC_STRING_INVALID_INDEX if the sequence is not found. */
/* Supplying an empty or invalid instance, or an empty sequence will result in a return value of CSC_STRING_INVALID_INDEX. */
CSC_SIZE_T CSCMETHOD CSC_AStringFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to find the first occurrence of a sequence of characters (supplied in the form of a C-style string) in the string held by the AString instance. */
/* The method returns the index of the character in the string, where the sequence starts, or CSC_STRING_INVALID_INDEX if the sequence is not found. */
/* Supplying an empty or invalid instance, a null pointer for pCStr or a pointer to an empty C-style string will result in a return value of CSC_STRING_INVALID_INDEX. */
CSC_SIZE_T CSCMETHOD CSC_AStringFindCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to find the first occurrence of a sequence of characters (supplied in the form of another AString instance) in the string held by the current AString instance. */
/* The method returns the index of the character in the string, where the sequence starts, or CSC_STRING_INVALID_INDEX if the sequence is not found. */
/* Supplying an empty or invalid instance for either the current AString instance or the instance supplied through pSrc will result in a return value of CSC_STRING_INVALID_INDEX. */
CSC_SIZE_T CSCMETHOD CSC_AStringFindString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to find the last occurrence of a sequence of characters in the string held by the AString instance. */
/* The method returns the index of the character in the string, where the sequence starts, or CSC_STRING_INVALID_INDEX if the sequence is not found. */
/* Supplying an empty or invalid instance, or an empty sequence will result in a return value of CSC_STRING_INVALID_INDEX. */
CSC_SIZE_T CSCMETHOD CSC_AStringRFindSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to find the last occurrence of a sequence of characters (supplied in the form of a C-style string) in the string held by the AString instance. */
/* The method returns the index of the character in the string, where the sequence starts, or CSC_STRING_INVALID_INDEX if the sequence is not found. */
/* Supplying an empty or invalid instance, a null pointer for pCStr or a pointer to an empty C-style string will result in a return value of CSC_STRING_INVALID_INDEX. */
CSC_SIZE_T CSCMETHOD CSC_AStringRFindCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to find the last occurrence of a sequence of characters (supplied in the form of another AString instance) in the string held by the current AString instance. */
/* The method returns the index of the character in the string, where the sequence starts, or CSC_STRING_INVALID_INDEX if the sequence is not found. */
/* Supplying an empty or invalid instance for either the current AString instance or the instance supplied through pSrc will result in a return value of CSC_STRING_INVALID_INDEX. */
CSC_SIZE_T CSCMETHOD CSC_AStringRFindString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to check whether the string held by the AString instance contains a sequence of characters. */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance contains the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringContainsSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to check whether the string held by the AString instance contains a sequence of characters (supplied in the form of a C-style string). */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance contains the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance or a null pointer for pCStr will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringContainsCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to check whether the string held by the current AString instance contains a sequence of characters (supplied in the form of another AString instance). */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance contains the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance for either the current AString instance or the instance supplied through pSrc will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringContainsString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to check whether the string held by the AString instance starts with a sequence of characters. */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance starts with the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringStartsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to check whether the string held by the AString instance starts with a sequence of characters (supplied in the form of a C-style string). */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance starts with the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance or a null pointer for pCStr will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringStartsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to check whether the string held by the current AString instance starts with a sequence of characters (supplied in the form of another AString instance). */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance starts with the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance for either the current AString instance or the instance supplied through pSrc will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringStartsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to check whether the string held by the AString instance ends with a sequence of characters. */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance ends with the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringEndsWithSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence);
/* Method used to check whether the string held by the AString instance ends with a sequence of characters (supplied in the form of a C-style string). */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance ends with the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance or a null pointer for pCStr will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringEndsWithCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr);
/* Method used to check whether the string held by the current AString instance ends with a sequence of characters (supplied in the form of another AString instance). */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance ends with the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Searching in or for an empty string will also result in a return value of CSC_STATUS_GENERAL_FAILURE. */
/* Supplying an invalid instance for either the current AString instance or the instance supplied through pSrc will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringEndsWithString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc);

/* Method used to check whether the string held by the AString instance matches a sequence of characters. */
/* As for all methods having a sequence as a parameter, when passing a sequence of zero length, the pointer can be a null pointer, as an empty sequence is also considered a valid sequence. */
/* The strict parameter can be used to specify whether the length of both strings should also match for the comparison, otherwise the comparison will only compare the content up to the length of the shorter string. */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance matches the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Supplying an invalid instance will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
/* Comparing two empty strings will result in CSC_STATUS_SUCCESS, while comparing an empty string with a non-empty string will result in CSC_STATUS_GENERAL_FAILURE, no matter the value of the strict parameter. */
CSC_STATUS CSCMETHOD CSC_AStringCompareSequence(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_SIZE_T numOfElements, _In_ CONST CSC_CHAR* CONST pSequence, _In_ CONST CSC_BOOLEAN strict);
/* Method used to check whether the string held by the AString instance matches a sequence of characters (supplied in the form of a C-style string). */
/* As for all methods having a C-style string as a parameter, the null terminator at the back of the C-style string is not considered part of the string's contents, passing a null pointer is not allowed. */
/* The strict parameter can be used to specify whether the length of both strings should also match for the comparison, otherwise the comparison will only compare the content up to the length of the shorter string. */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance matches the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Supplying an invalid instance or a null pointer for pCStr will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
/* Comparing two empty strings will result in CSC_STATUS_SUCCESS, while comparing an empty string with a non-empty string will result in CSC_STATUS_GENERAL_FAILURE, no matter the value of the strict parameter. */
CSC_STATUS CSCMETHOD CSC_AStringCompareCString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_CHAR* CONST pCStr, _In_ CONST CSC_BOOLEAN strict);
/* Method used to check whether the string held by the current AString instance matches a sequence of characters (supplied in the form of another AString instance). */
/* The strict parameter can be used to specify whether the length of both strings should also match for the comparison, otherwise the comparison will only compare the content up to the length of the shorter string. */
/* The method returns CSC_STATUS_SUCCESS if the string held by the AString instance matches the sequence, or CSC_STATUS_GENERAL_FAILURE if it doesn't. */
/* Supplying an invalid instance for either the current AString instance or the instance supplied through pSrc will result in a return value of CSC_STATUS_INVALID_PARAMETER. */
/* Comparing two empty strings will result in CSC_STATUS_SUCCESS, while comparing an empty string with a non-empty string will result in CSC_STATUS_GENERAL_FAILURE, no matter the value of the strict parameter. */
CSC_STATUS CSCMETHOD CSC_AStringCompareString(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_AString* CONST pSrc, _In_ CONST CSC_BOOLEAN strict);

/* Method used to retrieve the pointer to the allocated memory held by the underlying DynamicArray instance, storing the character array of the string managed by the AString instance. */
/* This method is practically similar to CSC_AStringGetCString, but semantically different. */
/* In contrast to CSC_AStringGetCString it will return the pointer to the allocated memory in the form of a pointer of type CSC_PVOID. */
/* If the given AString instance is invalid, the method will return a null pointer. */
CSC_PVOID CSCMETHOD CSC_AStringData(_In_ CONST CSC_AString* CONST pThis);
/* Method used to access the underlying character array of the AString instance as a C-style string, making it compatible with functions using standard C-style strings. */
/* If the given AString instance is invalid, the method will return a null pointer. */
CSC_CHAR* CSCMETHOD CSC_AStringGetCString(_In_ CONST CSC_AString* CONST pThis);
/* Method used to create a copy of the underlying DynamicArray instance holding the character array managed by the AString instance, including the hidden null terminator. */
/* It is mandatory to supply an uninitialized, zeroed DynamicArray instance for pSequenceData, as the method will copy-initialize the instance. */
/* Passing an invalid AString instance or a null pointer for pSequenceData will result in failure. */
CSC_STATUS CSCMETHOD CSC_AStringGetSequenceData(_In_ CONST CSC_AString* CONST pThis, _When_(return == CSC_STATUS_SUCCESS, _Out_) CSC_DynamicArray* CONST pSequenceData);

/* Method used to check whether the AString instance is currently not holding any characters. */
/* Keep in mind that the method returns a value of type CSC_STATUS, which shouldn't be interpreted as a boolean value. */
/* If the instance holds an empty string, the method will return CSC_STATUS_SUCCESS, whereas it will return CSC_STATUS_GENERAL_FAILURE, if the instance is holding a valid non-empty string. */
/* When the supplied instance is invalid, the return value will be CSC_STATUS_INVALID_PARAMETER. */
CSC_STATUS CSCMETHOD CSC_AStringIsEmpty(_In_ CONST CSC_AString* CONST pThis);
/* Method used to check whether the AString instance is a structurally valid, initialized instance. */
/* Keep in mind that the method returns a value of type CSC_STATUS, which shouldn't be interpreted as a boolean value. */
/* If the instance is structurally valid, the method will return CSC_STATUS_SUCCESS, otherwise it will return CSC_STATUS_INVALID_PARAMETER. */
/* The checkLength parameter can be used to specify whether the method should also check whether the length of the string matches the corresponding canonical length of the underlying DynamicArray instance. */
/* Internally the other methods never perform this check for performance reasons, as an invalid length can often be tolerated and can only form through direct manipulation of the underlying data. */
/* Hence this check is optional and can be used to infer whether the *Repair method should be called to fix any inconsistencies. */
CSC_STATUS CSCMETHOD CSC_AStringIsValid(_In_ CONST CSC_AString* CONST pThis, _In_ CONST CSC_BOOLEAN checkLength);

/* Method used to query the length of the string held by the AString instance, which represents the number of characters currently stored in the instance. */
/* Keep in mind that this method returns the length by inferring it from the element count of the underlying DynamicArray instance, which might be incorrect if the instance's underlying data was manipulated. */
/* Supplying an invalid instance will result in the return value CSC_STRING_INVALID_LENGTH. */
CSC_SIZE_T CSCMETHOD CSC_AStringGetLength(_In_ CONST CSC_AString* CONST pThis);
/* Method used to query the character capacity of the AString instance, which represents the number of characters it is able to hold in its underlying DynamicArray instance, excluding the hidden null terminator. */
/* Supplying an invalid instance will result in the return value CSC_STRING_INVALID_LENGTH. */
CSC_SIZE_T CSCMETHOD CSC_AStringGetCapacity(_In_ CONST CSC_AString* CONST pThis);
/* Method used to query the maximum amount of characters that can potentially be stored in the AString instance. */
/* Supplying an invalid instance will result in the return value CSC_STRING_INVALID_LENGTH. */
CSC_SIZE_T CSCMETHOD CSC_AStringGetMaxLength(_In_ CONST CSC_AString* CONST pThis);
/* Method used to obtain a pointer to the IBaseInterface of the AString instance. */
/* The IBaseInterface pointer can further be used to either pass the instance in a polymorphic way, or query the instance for other interfaces that it implements. */
/* Supplying an invalid instance will result in the return of a null pointer. */
CSC_IBaseInterface* CSCMETHOD CSC_AStringGetIBaseInterface(_In_ CONST CSC_AString* CONST pThis);
/* Method used to obtain a pointer to the IContainer interface of the AString instance. */
/* The IContainer interface pointer can further be used to treat the instance as a generic IContainer instance, such as when implementing type-agnostic sorting algorithms. */
/* Supplying an invalid instance will result in the return of a null pointer. */
CSC_IContainer* CSCMETHOD CSC_AStringGetIContainer(_In_ CONST CSC_AString* CONST pThis);
/* Method used to obtain a pointer to the IIterable interface of the AString instance. */
/* The IIterable interface pointer can further be used to treat the instance as a generic IIterable instance, such as when binding an iterator to the instance. */
/* Supplying an invalid instance will result in the return of a null pointer. */
CSC_IIterable* CSCMETHOD CSC_AStringGetIIterable(_In_ CONST CSC_AString* CONST pThis);
/* Method used to obtain the pointer to the IAllocator interface that the AString instance utilizes. */
/* Supplying an invalid instance will result in the return of a null pointer. */
CSC_IAllocator* CSCMETHOD CSC_AStringGetIAllocator(_In_ CONST CSC_AString* CONST pThis);

/* Function used to obtain a pointer to the IContainer virtual table of the AString type. */
/* As this is a function and not a method, a AString instance is not required to query the pointer to the virtual table. */
/* Querying the pointer is necessary when using the AString type as a nested container in another container. */
/* Alternatively, a pointer to the IContainer interface of an existing AString instance can also be used to obtain the pointer, through the IContainer interface. */
CONST CSC_IContainerVirtualTable* CSCAPI CSC_AStringGetIContainerVTable();

#ifdef __cplusplus
}
#endif

#endif
