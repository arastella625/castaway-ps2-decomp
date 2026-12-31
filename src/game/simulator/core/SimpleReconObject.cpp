#include "game/simulator/core/SimpleReconObject.h"

#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/ObjectSaveTypeTable.h"
#include "game/simulator/core/UserDataSaveLoad.h"
#include "game/simulator/core2/FamilyImpl.h"
#include "game/simulator/core2/ThumbnailLoader.h"
#include "game/simulator/objectdata/XObjLang.h"

// Saving cuts the ID to its low half first (FamilyImpl::SaveFamily passes the full word).
template <class T>
inline int SaveInline(T *object, iResFile *file, int type, int id, int version)
{
    s16 shortID = id;
    SimpleReconObject<T> recon(object, type);
    ReconBuilder builder;
    return builder.Compact(&recon, version, file, shortID);
}

template <class T>
inline int LoadInline(T *object, iResFile *file, int type, s16 id, int *version)
{
    SimpleReconObject<T> recon(object, type);
    ReconBuilder builder;
    return builder.Reconstitute(&recon, file, id, version);
}

// The game's copies of the save and load templates, one set for each class streamed whole into a
// resource.
#define SIMPLE_RECON(T)                                                                        \
    template <>                                                                                \
    void SimpleReconObject<T>::DoStream(ReconBuffer *buffer, int version)                      \
    {                                                                                          \
        mObject->DoStream(buffer, version);                                                    \
    }                                                                                          \
    template <>                                                                                \
    u32 SimpleReconObject<T>::GetType()                                                        \
    {                                                                                          \
        return mType;                                                                          \
    }                                                                                          \
    extern template class SimpleReconObject<T>;

#define RECON_SAVE(T)                                                                          \
    template <>                                                                                \
    int ReconSaveObject(T *object, iResFile *file, int type, int id, int version)              \
    {                                                                                          \
        return SaveInline(object, file, type, id, version);                                    \
    }

#define RECON_LOAD(T)                                                                          \
    template <>                                                                                \
    int ReconLoadObject(T *object, iResFile *file, int type, s16 id, int *version)             \
    {                                                                                          \
        SimpleReconObject<T> recon(object, type);                                              \
        ReconBuilder builder;                                                                  \
        return builder.Reconstitute(&recon, file, id, version);                                \
    }

SIMPLE_RECON(FamilyImpl)
SIMPLE_RECON(House)
SIMPLE_RECON(cSimulator)
SIMPLE_RECON(ObjectFolder)
SIMPLE_RECON(ObjectModule)
SIMPLE_RECON(Neighborhood)
SIMPLE_RECON(UserDataSaveLoad)
SIMPLE_RECON(ThumbnailLoader)
SIMPLE_RECON(ObjectSaveTypeTable)

RECON_SAVE(FamilyImpl)
RECON_SAVE(ObjectFolder)
RECON_SAVE(ObjectModule)
RECON_SAVE(Neighborhood)
RECON_SAVE(UserDataSaveLoad)
RECON_SAVE(ThumbnailLoader)
RECON_SAVE(ObjectSaveTypeTable)

RECON_LOAD(FamilyImpl)
RECON_LOAD(House)
RECON_LOAD(cSimulator)
RECON_LOAD(ObjectFolder)
RECON_LOAD(ObjectModule)
RECON_LOAD(Neighborhood)
RECON_LOAD(ObjectSaveTypeTable)

template <>
void ReconLoadObject(UserDataSaveLoad *object, Memory::HandleNode *node, int type, int *version)
{
    SimpleReconObject<UserDataSaveLoad> recon(object, type);
    ReconBuilder builder;
    builder.Reconstitute(&recon, node, version);
}

// Wii: ReconStreamPtrVector<T>, a vector of objects as something that streams itself.
template <class T>
class ReconStreamPtrVector {
public:
    typedef eastl::vector<T *, eastl::allocator> Items;
    Items &mItems; // 0x00
    int mType;     // 0x04

    ReconStreamPtrVector(Items &items, int type) : mItems(items), mType(type) {}
};
extern template class SimpleReconObject<ReconStreamPtrVector<Neighbor> >;

template <>
int ReconSavePtrVector(eastl::vector<Neighbor *, eastl::allocator> &objects, iResFile *file, int type, int id,
                       int version)
{
    ReconStreamPtrVector<Neighbor> items(objects, type);
    return SaveInline(&items, file, type, id, version);
}

template <>
int ReconLoadPtrVector(eastl::vector<Neighbor *, eastl::allocator> &objects, iResFile *file, int type, s16 id,
                       int *version)
{
    ReconStreamPtrVector<Neighbor> items(objects, type);
    return LoadInline(&items, file, type, id, version);
}
