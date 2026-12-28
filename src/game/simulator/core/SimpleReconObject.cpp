#include "game/simulator/core/SimpleReconObject.h"

#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/FamilyImpl.h"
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

RECON_SAVE(FamilyImpl)
RECON_SAVE(ObjectFolder)
RECON_SAVE(ObjectModule)
RECON_SAVE(Neighborhood)

RECON_LOAD(FamilyImpl)
RECON_LOAD(House)
RECON_LOAD(cSimulator)
RECON_LOAD(ObjectFolder)
RECON_LOAD(ObjectModule)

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
