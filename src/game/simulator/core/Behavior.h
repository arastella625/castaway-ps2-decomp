#ifndef GAME_SIMULATOR_CORE_BEHAVIOR_H
#define GAME_SIMULATOR_CORE_BEHAVIOR_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/utility/StackString.h"

class StringBuffer;

// One instruction of a tree, 12 bytes, as stored in a BHAV chunk. Field names are ours. The
// offsets and meanings come from TreeSim::DoNodeAction and DoNodeActionPrimitive; tools/bhav.py
// checks them against every tree on the disc.
struct BehaviorNode {
    u16 mOpcode;     // 0x00  low 15 bits: below 0x100 a primitive, else a tree to call
    u8 mTrueTarget;  // 0x02  a node index, or 0xfd error, 0xfe return true, 0xff return false
    u8 mFalseTarget; // 0x03
    s16 mParams[4];  // 0x04  eight operand bytes; all 0xff means "no parameters given"

    s16 GetPrimCode() const { return mOpcode & 0x7fff; }
    s16 GetTreeID() const { return mOpcode & 0x7fff; }
};
STATIC_ASSERT(BehaviorNode_size, sizeof(BehaviorNode) == 12);

// The first bytes of a BHAV chunk's body, as ObjectDataBehaviorTree reads them. Names are ours.
struct BehaviorHeader {
    s16 mSignature; // 0x00  0x8000 to 0x8002; older signatures limit the two counts below
    s16 mNumNodes;  // 0x02
    u8 mType;       // 0x04  4 makes TreeSim::Gosub start at the node in the first parameter
    u8 mNumParams;  // 0x05
    u8 mNumLocals;  // 0x06
    u8 field_0x7;   // 0x07  0 on every tree on the disc
    u8 field_0x8;   // 0x08
};

// Wii: IConsoleUnknown, the reference-counted base. A base with only a vptr puts it at offset 0,
// where a class with no base would put it last.
class IConsoleUnknown {
public:
    // An interface ID and where to put the pointer; 1 is every class's own (core2's
    // QueryInterface bodies).
    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
};

// Wii: ObjectDataID, a resource's namespace (its file) and resource ID. Both builds copy the
// short with lhu/sh (the copy constructor 0x25C5C8 and operator= 0x25C5E0), so +6 is padding.
class ObjectDataID {
public:
    u32 field_0x0; // 0x00  Wii: SetNamespaceID
    u16 field_0x4; // 0x04  Wii: SetResourceID

    // Declared so that classes holding an ID still get implicit constructors; never defined.
    ObjectDataID();
    ObjectDataID(u32 resFile, u16 id);
    ObjectDataID(const ObjectDataID &other);
    ObjectDataID &operator=(const ObjectDataID &other);
    bool operator==(const ObjectDataID &other) const;
    u32 GetNamespaceID() const { return field_0x0; }
    u16 GetResourceID() const { return field_0x4; }
    void SetNamespaceID(u32 id);
    void SetResourceID(u16 id);
};

// Wii: ObjectDataBehaviorTree, one loaded tree. Virtual functions are in Wii vtable order as far
// as the interpreter reaches. The class is abstract; the resource and IFF forms derive from it.
class ObjectDataBehaviorTree : public IConsoleUnknown {
public:
    // The pure slots are __pure_virtual in this class's own vtable (0x4BD7F8).
    virtual ObjectDataID GetDataID() const; // slot 0, 0x25BE40: a copy of mID
    virtual int LoadFromDataID(const ObjectDataID &id) = 0;
    // Slot 5: the resource and IFF trees' LoadOnlyNameAndIDFromIndex pass both arguments on.
    virtual int LoadFromIndex(u32 index, int a) = 0;
    virtual int SaveDataByID(const ObjectDataID &id) = 0;
    virtual int GetResourceName(StringBuffer &name) const;
    virtual int SetResourceName(const StringBuffer &name);
    virtual int GetDataSourceType() const = 0;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a) = 0;
    // Inline: the subclasses' destructors store this vtable without a call, and the copy the
    // vtable points at is 0x25BE80.
    virtual ~ObjectDataBehaviorTree() {}
    virtual int GetFromDataID(const ObjectDataID &id) = 0;

    s16 mResID;              // 0x04  Wii: SetResID, from the IFF file's own ID for the tree
    u8 pad_0x6[0x2];
    s32 mLoaded;             // 0x08  Wii a byte at +6; the subclasses free their data when set
    StackString<64> mResourceName; // 0x0c  GetResourceName and SetResourceName
    BehaviorHeader *mHeader; // 0x54
    ObjectDataID mID;        // 0x58

    ObjectDataBehaviorTree() : mResID(0), mLoaded(0), mResourceName(""), mHeader(0), mID(0, 0) {}

    void SetResID(s16 id) { mResID = id; }
    // Wii: GetStructVersion and GetTreeVersion, the header's signature and its byte at +8.
    s16 GetStructVersion() const { return mHeader->mSignature; }
    // GetTreeVersion is also a function (0x25BFF0); SaveDataByID inlines this twin.
    u8 GetTreeVersionInline() const { return mHeader->field_0x8; }
    u8 GetTreeVersion() const; // 0x25BFF0
    // Inline copies of the out-of-line bodies in Behavior.cpp, for IFFBehaviorTree::SaveDataByID.
    s16 GetNumNodesInline() const { return mHeader->mNumNodes; }
    u8 GetTypeInline() const { return mHeader->mType; }
    BehaviorNode *GetNodeInline(u32 index) const
    {
        return (BehaviorNode *)((u8 *)mHeader + 0xc + index * sizeof(BehaviorNode));
    }
    u8 GetType() const;
    s16 GetNumNodes() const;
    u8 GetNumParams() const;
    u8 GetNumLocals() const;
    BehaviorNode *GetNode(u32 index) const;
};

// Wii: ConsoleAutoRefCount, a smart pointer. It releases its object when it goes out of scope.
template <class T>
class ConsoleAutoRefCount {
public:
    T *mObject;

    ConsoleAutoRefCount(T *object = 0) : mObject(object) {}
    ConsoleAutoRefCount(const ConsoleAutoRefCount &other);
    ~ConsoleAutoRefCount()
    {
        if (mObject)
            mObject->Release();
    }
    // For a function that fills the pointer in: what it held is released first.
    T **AsPPTypeParam()
    {
        if (mObject) {
            mObject->Release();
            mObject = 0;
        }
        return &mObject;
    }
    T *operator->() const { return mObject; }
    operator T *() const { return mObject; }
    void operator=(T *object)
    {
        if (object == mObject)
            return;
        if (object)
            object->AddRef();
        if (mObject)
            mObject->Release();
        mObject = object;
    }
    void operator=(const ConsoleAutoRefCount &other)
    {
        if (&other != this)
            *this = other.mObject;
    }
};

// Wii: ISmartDataFactory. Slots 3 and 4 are Wii's two CreateObject overloads (the names here
// are ours); SmartDataFactory adds SetDataProvider and its destructor (slots 5 and 6).
class ISmartDataFactory : public IConsoleUnknown {
public:
    // Wii: ISmartDataFactory::tDataProvider, which source a kind of data comes from.
    enum tDataProvider { };
    virtual int GetData(u32 kind, const ObjectDataID &id, void *result);
    // The fifth entry: the same, by resource file alone (SlotLoader::Load). The name is ours.
    virtual int GetDataByResFile(u32 kind, u32 resFile, void *result);
};
ISmartDataFactory *GetSmartDataFactory();

class ObjSelector;
class ObjectDataBehaviorConstants;

// Finds trees for an object: its own (private), its group's (semi-global) and the global ones.
extern u32 sGlobNamespaceID;

// Wii: Language, what Behavior::Init is given first: how a kind of tree describes itself. Slots
// in the Wii vtable's order; on PS2 (0x4BCE00) all but the destructor and the last two are pure.
class Behavior;
class StringBuffer;

class Language {
public:
    virtual ~Language() {} // 0x2461C8
    virtual void GetTreeTypeName(int type, StringBuffer &name) = 0;
    virtual void GetNodeText(Behavior *behavior, s16 treeID, const BehaviorNode *node,
                             StringBuffer &text) = 0;
    virtual void GetPrimName(s16 primitive, StringBuffer &name) = 0;
    virtual int CountPrimitives() = 0;
    virtual int IsSingleExit(const BehaviorNode *node); // 0x257E90
    // The function that swaps a node's operand bytes; none on either build.
    virtual int GetSwizzler();                          // 0x257E98
};

class Behavior : public IConsoleUnknown {
public:
    virtual ~Behavior(); // 0x1E8468
    virtual void Init(Language *language, ObjSelector *selector); // 0x246418
    virtual u32 GetResFileID(s16 treeID);
    virtual int CountTrees(s16 treeClass) = 0;
    virtual int GetTreeByIndex(int index, s16 treeClass, ObjectDataBehaviorTree **result) = 0;
    virtual s16 GetTreeIDByName(const char *name) = 0;

    ObjSelector *mSelector; // 0x04
    Language *mLanguage;    // 0x08  Wii: GetLanguage
    int field_0xc;          // 0x0c  what mLanguage's GetSwizzler returned

    // Wii: GetTreeIDByNameFast only calls GetTreeIDByName. The PS2 callers make the virtual call
    // themselves: an inline wrapper would sign-extend the result again (BroadcastMessage).

    // The behaviours alive: Init counts up, and the last destructor frees the cached trees.
    static int s_count; // 0x49245C  Name ours.
    // The body of Init, which ResourceBehavior::Init has inline.
    inline void InitInline(Language *language, ObjSelector *selector);
    bool IsNodeReachable(s16 treeID, int node); // 0x1E8820

    static eastl::vector<ObjectDataBehaviorTree *, eastl::allocator> s_cachedTrees;

    int GetNode(s16 treeID, s16 node, BehaviorNode *result);
    int GetNodeRef(s16 treeID, s16 node, BehaviorNode **result);
    // Wii takes a short; ObjSelector's callers pass HasFunction's int unnarrowed.
    int GetCumulativeTreeVersion(int treeID); // 0x1E8930
    // The game has GetNode as a function and also inlines it.
    int GetNodeInline(s16 treeID, s16 node, BehaviorNode *result)
    {
        BehaviorNode *ref = 0;
        int found = GetNodeRef(treeID, node, &ref);
        if (found)
            *result = *ref;
        return found;
    }
    int GetTree(s16 treeID, ObjectDataBehaviorTree **result, bool load);
    inline int GetTreeInline(s16 treeID, ObjectDataBehaviorTree **result, bool load); // ResourceBehavior.h
    u32 GetNamespaceID();
    u32 GetGlobNamespaceID();
    inline u32 GetNamespaceIDInline();
    inline u32 GetSemiGlobalNamespaceIDInline();
    // 0 a primitive, 1 global, 2 private, 3 semi-global.
    static s16 GetTreeClass(s16 id)
    {
        if ((u16)id < 0x100)
            return 0;
        if ((u16)(id - 0x100) < 0xf00)
            return 1;
        if ((u16)(id - 0x2000) < 0x329)
            return 3;
        if ((u16)(id - 0x1000) < 0x1000)
            return 2;
        return 0;
    }
    inline ObjectDataBehaviorConstants *GetConstants(s16 id, ObjectDataBehaviorConstants **constants);

    static bool IsDefaultParam(const s16 *param)
    {
        return ((const int *)param)[0] == -1 && ((const int *)param)[1] == -1;
    }
};

#endif
