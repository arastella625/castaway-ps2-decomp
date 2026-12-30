// EA's string-as-vector's Insert for a list of files and their states (AptStringVector.h).
#define EASTRINGC_DEFER_INLINES
#include "AptFile.h"
#include "AptFileSavedInputState.h"
#include "AptStringVector.h"

template <>
template <>
void AptStringVector<AptFileSavedInputState>::Insert(const AptFileSavedInputState *const &first,
                                                     const AptFileSavedInputState *const &last,
                                                     const DbgIterator &at)
APTSTRINGVECTOR_INSERT(AptFileSavedInputState)

template <>
template <>
void AptStringVector<AptSharedPtr<AptFile> >::Insert(const AptSharedPtr<AptFile> *const &first,
                                                     const AptSharedPtr<AptFile> *const &last,
                                                     const DbgIterator &at)
APTSTRINGVECTOR_INSERT(AptSharedPtr<AptFile>)
