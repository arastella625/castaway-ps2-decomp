#include "engine/resource/ERAnim.h"
#include "engine/resource/ResourceTArray.h"

// The array a clip's notes are copied into (CameraDirector::ProcessAnimEvents).
template <> TArray<EAnimNote, TArrayERAnimAllocator>::TArray()
{
    Init();
}

template <> TArray<EAnimNote, TArrayERAnimAllocator>::~TArray()
{
    DeallocateBody();
}

template <> TArray<EAnimNote, TArrayERAnimAllocator> &
TArray<EAnimNote, TArrayERAnimAllocator>::operator=(const TArray<EAnimNote, TArrayERAnimAllocator> &other)
{
    return AssignBody(other);
}
