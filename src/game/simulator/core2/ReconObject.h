#ifndef GAME_SIMULATOR_CORE2_RECONOBJECT_H
#define GAME_SIMULATOR_CORE2_RECONOBJECT_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"

class ReconBuffer;

class iResFile;
namespace Memory { class HandleNode; }

// Wii: ReconSaveObject<T>(T *, iResFile *, int type, short id, int), which streams an object
// into a resource; PS2 passes the ID as a full word. 0 is success (FamilyImpl::SaveFamily).
// The FamilyImpl instance is 0x258030.
template <class T>
int ReconSaveObject(T *object, iResFile *file, int type, int id, int a);

// Wii: ReconLoadObject<T>(T *, iResFile *, int type, short id, int *version), the reverse. The
// cSimulator instance is 0x256290 and House's 0x2562F0.
// Wii: ReconSavePtrVector<T>(vector<T *> &, iResFile *, int type, short id, int), each object of
// a vector in one resource. The Neighbor instance is 0x2569F0 (Neighborhood::Save).
template <class T>
int ReconSavePtrVector(eastl::vector<T *, eastl::allocator> &objects, iResFile *file, int type, int id, int a);

// Wii: DoContainerStream<Container, Value>, which streams the count and then each value
// (RelMatrixImpl's RelArray, IFFResMap's lists).
template <class Container, class Value>
void DoContainerStream(Container &container, Value *first, ReconBuffer *buffer, int version);

template <class T>
int ReconLoadObject(T *object, iResFile *file, int type, s16 id, int *version);

// Wii: ReconLoadPtrVector<T>(vector<T *> &, iResFile *, int type, short id, int *version).
template <class T>
int ReconLoadPtrVector(eastl::vector<T *, eastl::allocator> &objects, iResFile *file, int type, s16 id, int *version);

// Wii: ReconSaveObject<T>(T *, int type, int), into a new handle (IFFResFile2::Close).
template <class T>
Memory::HandleNode *ReconSaveObject(T *object, int type, int a);

// Wii: the same from a resource already found.
template <class T>
void ReconLoadObject(T *object, Memory::HandleNode *node, int type, int *version);

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// Wii: ReconObject, the base of what a save streams. Its vtable (0x4B77F8) is the Wii one:
// the destructor, DoStream, GetType. With no data the vptr is its only member.
class ReconObject {
public:
    virtual ~ReconObject();
    virtual void DoStream(ReconBuffer *a, int b);
    virtual u32 GetType(); // 'Rcon'
};

#endif
