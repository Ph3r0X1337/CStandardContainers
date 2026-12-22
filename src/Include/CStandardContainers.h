#ifndef CSC_INCLUDE
#define CSC_INCLUDE

/* CSC_FLAT_INCLUDE can be commented out to use the regular folder structure of the CSC source, expecting header files in corresponding directories. */
/* #define CSC_FLAT_INCLUDE */

#ifndef CSC_FLAT_INCLUDE

#include "../Configuration/Configuration.h"

#include "../Interfaces/IAllocator.h"
#include "../Interfaces/IBaseInterface.h"
#include "../Interfaces/IContainer.h"
#include "../Interfaces/IIterable.h"
#include "../Interfaces/IIterator.h"

#include "../Utils/MemoryUtils.h"
#include "../Utils/StringUtils.h"

#include "../Containers/DynamicArray/DynamicArray.h"
#include "../Containers/LinkedList/LinkedList.h"
#include "../Containers/String/AString.h"

#include "../Iterators/BasicIterator/BasicIterator.h"

#else

#include "Configuration.h"

#include "IAllocator.h"
#include "IBaseInterface.h"
#include "IContainer.h"
#include "IIterable.h"
#include "IIterator.h"

#include "MemoryUtils.h"
#include "StringUtils.h"

#include "DynamicArray.h"
#include "LinkedList.h"
#include "AString.h"

#include "BasicIterator.h"

#endif

#endif
