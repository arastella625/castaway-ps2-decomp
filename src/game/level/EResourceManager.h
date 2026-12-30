#ifndef GAME_LEVEL_ERESOURCEMANAGER_H
#define GAME_LEVEL_ERESOURCEMANAGER_H

#pragma interface

#include "common/types.h"
#include "engine/manager/FreeResourceManager.h"
#include "common/EString.h"
#include "base/core/EThreadMutex.h"
#include "common/eastl.h"

class EAHeap;
class EResource;
class EArchiveFile;
class EFile;
class EResourceManager;

// Wii: ResourceHeap, the heap resources load into (EResourceManager::GetHeap returns it).
// The name list's "AnimationHeap" for this address is wrong: 0x3BD520 is AnimationHeap.
EAHeap *ResourceHeap(); // 0x3BF780
// Wii names; the managers' GetHeap overrides return these.
EAHeap *AudioHeap();     // 0x3BD340
EAHeap *AnimationHeap(); // 0x3BD520
EAHeap *ShaderHeap();    // 0x3BD430
EAHeap *FlashesHeap();   // 0x3BD610
EAHeap *TextureHeap();   // 0x3BD700
EAHeap *ModelHeap();     // 0x3BD7F0

// Wii: EResourceManager, the base of the managers that load, cache and free one kind of
// resource. Fields from the Wii constructor: a mutex at 4, a name at 0x4C, the
// FreeResourceManager at 0x60 (PS2 0x54), a resource map at 0xD14. PS2 keeps the vptr after
// the fields, at 0xD34, where every virtual call in these functions reads it.
// Wii: EResourceMap, the manager's id-to-resource table. Only RemoveAll is declared.
class EResourceMap {
public:
    struct Entry {
        u32 mID;              // 0x0
        EResource *mResource; // 0x4
    };
    Entry *mData;   // 0x00  heap block, sorted by id; RemoveAll frees it
    int field_0x4;  // 0x04  the number of entries
    int field_0x8;  // 0x08
    int field_0xc;  // 0x0C
    int field_0x10; // 0x10

    EResourceMap();   // 0x413298
    ~EResourceMap();  // 0x4132B8
    // Wii: makes room for `capacity` resources; the name is for the log.
    void SetCapacity(int capacity, const char *name); // 0x4133A0
    void RemoveAll(); // 0x413438
    bool Find(u32 id, EResource **resource); // 0x413300
    // Wii: false when the id is already in the table.
    bool Insert(EResourceManager *manager, u32 id, EResource *resource, const char *name); // 0x40E0D8
    bool Remove(u32 id); // 0x40E328

    // The entry with this id, or where it would go.
    int FindIndex(u32 id) const
    {
        int low = 0;
        int high = field_0x4;
        while (low < high) {
            int middle = (low + high) >> 1;
            if (mData[middle].mID < id)
                low = middle + 1;
            else if (id < mData[middle].mID)
                high = middle;
            else
                return middle;
        }
        return low;
    }
};

// PS2 vtable 0x501E98: the destructor (0x4121D8) stores it, and EDatasetManager's destructor
// stores it again for its base. Slot 11 is pure.
class EResourceManager {
public:
    // Wii: DelRef's mode argument; EResource::DelRef passes 1.
    typedef int DelRefMode;

    // Wii: ResourceIndexRecord, 12 bytes (the stride of the vector's DoInsertValue, 0x40E7F8).
    struct ResourceIndexRecord {
        int field_0x0; // 0x0
        int field_0x4; // 0x4
        int field_0x8; // 0x8

        static bool CheckPos(const ResourceIndexRecord &a, const ResourceIndexRecord &b); // 0x410520
    };

    // An archive's index. The ids come first, sorted, then an offset and a size for each. A
    // count of 0 means the longer header: the count is in the next word, the ids start at 0x14.
    // LookupId reads both forms. Our name.
    struct ResourceIndex {
        int mCount;     // 0x0
        int mLongCount; // 0x4
        u8 pad_0x8[0x6];
        u16 mExtraSize; // 0xe  longer header only: bytes kept for each id after the records
    };

    EThreadMutex mMutex;       // 0x00  Wii 4 (after Wii's vptr); 0x38 bytes here, 0x40 on Wii
    // Init stores its argument here first, on both builds (PS2 0x40CDE0, Wii +0x44), and
    // CalcPath builds the path from it.
    const char *mName;         // 0x38  Wii 0x44
    // Init sets it from the name: 1 "shaders", 2 "textures", and on through its strcmp
    // chain, along with the map's capacity for that kind (Wii +0x48, the same chain).
    int mKind;                 // 0x3C  Wii 0x48
    // CalcPath: "DATA/" + the name cut to 8 characters + ".arc", in upper case (the Wii
    // body is the same). Shutdown empties it.
    EString mPath;             // 0x40  Wii 0x4C
    int field_0x44;            // 0x44  Wii 0x50 (a byte there); Shutdown clears it
    ResourceIndex *field_0x48; // 0x48
    EFile *mArchive;           // 0x4C  Wii 0x58; CloseArchiveFile destroys it
    int field_0x50;            // 0x50
    FreeResourceManager mFree; // 0x54  Wii 0x60
    u32 mDiscOffset;           // 0xCF8  Wii: SetDiscOffset, the archive's place on the disc
    u32 pad_0xcfc[2];
    EResourceMap mMap;         // 0xD04  Wii 0xD14
    // Wii: an eastl::map<u32, u32> (its find is 0x4142B0); the destructor frees its tree.
    eastl::map<u32, u32, eastl::less<u32>, eastl::allocator> mIdMap; // 0xD18  Wii 0xD28
    // vptr                       0xD34

    EResourceManager(); // 0x412130
    // Wii: a function; inlined on PS2 (ESimsApp::InitManagerArcOffsets1).
    void SetDiscOffset(u32 offset) { mDiscOffset = offset; }
    virtual ~EResourceManager();
    virtual void Init(const char *name);                       // 0x40CDE0
    virtual void Shutdown();                                   // 0x412288
    virtual EResource *AddRefAsync(u32 id);                    // 0x4128A0
    virtual EResource *AddRefAsync(const char *name);          // 0x412858
    virtual EArchiveFile *GetArchiveFile();                    // 0x40D378
    virtual EAHeap *GetHeap();
    virtual int GetAllocationFlags() const;
    virtual bool CanCache();
    virtual bool CanCache(EResource *resource);                // 0x4104F0
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags) = 0;

    // Wii: EResource's destructor calls it on the owning manager.
    void ResourceDestructing(EResource *resource); // 0x412B00
    // Wii: EResource::DelRef hands owned resources here.
    void DelRef(EResource *resource, DelRefMode mode); // 0x40DFA0
    // Wii: EDatasetManager::DelRef(id, mode); PS2 calls this one (NeighborhoodState::Shutdown).
    void DelRef(u32 id, DelRefMode mode); // 0x40DD78
    // Wii: DelRefAsync(id, mode); StartScreenStartState::Shutdown calls it where the Wii does.
    void DelRefAsync(u32 id, DelRefMode mode); // 0x40DE70
    // Wii: EDatasetManager::DelRef(name, mode); PS2 calls this one, in this class's range
    // (CasSceneDefault::PlayClosingSequence).
    void DelRef(const char *name, DelRefMode mode); // 0x412938
    int MakeSpace();
    void CloseArchiveFile(); // 0x4122F8
    void CalcPath();         // 0x40D290
    // Wii: addRef(id, file, size, sync), what the AddRef and AddRefAsync forms call.
    EResource *addRef(u32 id, EFile *file, u32 size, bool sync); // 0x40DA70
    EResource *GetRef(u32 id);                    // 0x40D9C0
    void AddRefAll();                                  // 0x40D5F8  Wii's name
    void AddRef(EResource *resource);             // 0x4128D0
    // Wii: AddRef(id, file, a). symbols.txt also names 0x4127D8 EQuickdataManager::AddRef,
    // the same function reached through the quickdata manager.
    EResource *AddRef(u32 id, EFile *file, int a); // 0x4127D8
    // Wii: takes a reference only if the resource is already loaded; 0 when it is not.
    bool TryIncrementResource(u32 id, EResource **resource); // 0x40DBC0
    // Wii: loads the resource now if it is neither loaded nor queued, through AddRefAsync and
    // the loader's slot 11; true once it is loaded.
    bool PreloadResource(u32 id);                 // 0x412528
    bool PreloadResource(const char *name);       // 0x4125D8
    bool IsLoaded(u32 id);                        // 0x412A80
    void AddResource(EResource *resource, u32 id);            // 0x4126A0
    void LogResourceLoad(EResource *resource);                // 0x4126C0
    void AddResource(EResource *resource, u32 id, bool flag); // 0x4126C8
    EResource *AddRef(const char *name, EFile *file, int a);  // 0x4127F8
    // Wii: the id of a resource name (a checksum; 0 for none).
    static u32 CalcId(const char *name, bool a);  // 0x412B08
    // Wii: the resource's size in the archive, 0 for one it doesn't hold. (The name list has
    // this address as IsValid, which the Wii builds as a call to GetSize and a test.)
    u32 GetSize(u32 id);                               // 0x412A50
    bool IsValid(u32 id) { return GetSize(id) != 0; }
    u32 GetOffset(u32 id);                             // 0x412A20  our name
    // Wii: where a resource is in the archive; false for one it doesn't hold.
    bool LookupId(u32 id, u32 &offset, u32 &size);     // 0x40D4C8
    int GetIdIndex(u32 id);                            // 0x412368  our name; -1 for none
    // Its body and GetIdCount's, which the functions in EResourceManager.cpp inline.
    inline int GetIdIndexInline(u32 id);
    inline int GetIdCountInline();
    int GetIdCount();                                  // 0x412350  our name
    void DelRefAll();                                  // 0x412400
    EResource *GetRef(const char *name);               // 0x4124A0
    u32 ReadData(void *buffer, u32 offset, u32 size);  // 0x4124D8
    void DelRefAsync(const char *name, DelRefMode mode); // 0x412980
    void Detach(EResource *resource);                  // 0x4129C8
    void AddDelRefAll(); // 0x40D7D0
    bool FreeOverFlowUnreferencedResources();
    bool FreeUnreferencedResources();
    u32 GetUnreferencedResourceCount();
    void *Alloc(unsigned long size, unsigned int alignment);
    void Free(void *block);
};

#endif
