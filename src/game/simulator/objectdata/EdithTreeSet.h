#ifndef GAME_SIMULATOR_OBJECTDATA_EDITHTREESET_H
#define GAME_SIMULATOR_OBJECTDATA_EDITHTREESET_H

#include "common/types.h"
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"

struct BehaviorHeader;

// Wii: EREdithTreeSet, a namespace's behaviour trees as one resource. Declared here for
// ResourceBehaviorTree, which takes a tree's body out of it; its own code is engine/resource.
class EREdithTreeSet : public EResource {
public:
    u8 pad_0x14[0x4]; // 0x14  New allocates 0x20 bytes
    int mNumTrees;    // 0x18  Wii: GetNumTrees (ResourceBehavior::CountTrees)
    u8 pad_0x1c[0x4];

    // PS2 vtable 0x5054B0; the type-info object is named "EREdithTreeSet" by its static
    // initializer. The slots are engine/resource/EREdithTreeSet.cpp's.
    static ETypeInfo m_typeInfo; // 0x5B94D0

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EREdithTreeSet();            // 0x450F48
    virtual void Read(EStream &stream);   // 0x451018  a trap on PS2 and Wii
    virtual void Write(EStream &stream);  // 0x451008  a trap on PS2 and Wii

    // A binary search of 12-byte entries by tree ID; the body at +8, or 0 (Wii body).
    BehaviorHeader *GetBehaviorTree(int id); // 0x451028
    // The ID of the tree at a 1-based index (Wii name; ResourceBehaviorTree::LoadFromIndex).
    int GetTreeIDByIndex(int index);         // 0x451090
    int GetTreeIDByName(const char *name);   // 0x4510C8
    EREdithTreeSet();                                   // 0x450F08

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x450DC8
    static void Construct(EREdithTreeSet *object);      // 0x450E00
    static void Destruct(EREdithTreeSet *object);       // 0x450E20

    void Load(EFile *file, u32 id);                     // 0x43E4C0  Wii name and signature
};

// Wii: EEdithTreeSetMan, the manager of those resources. Declared with the one pure slot so
// that the object below can be.
// PS2 vtable 0x501A50.
class EEdithTreeSetMan : public EResourceManager {
public:
    virtual ~EEdithTreeSetMan();
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern EEdithTreeSetMan _edithtreesetman; // 0x589788

#endif
