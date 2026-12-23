#ifndef GAME_SIMULATOR_CORE_CXMTOBJECT_H
#define GAME_SIMULATOR_CORE_CXMTOBJECT_H

#include "game/simulator/core/cXObject.h"

// Wii: ObjDefinition, what cXObject's mDef points to. cXObject.h still reads mDef as s16 words;
// only the call cXMTObject::Initialize makes is declared.
class ObjDefinition {
public:
    u8 pad_0x0[0xbc];
    s16 mResourceID; // 0xbc  ObjectDataObjDefinition takes it as its resource ID
    u8 pad_0xbe[0x2];
    u32 pad_0xc0;   // 0xc0  0xC4 bytes, from what SaveToIFFFile allocates

    void GetMultiTileOffsets(int *x, int *y) const; // 0x253278
};

// Wii: CardinalRotateCoords<T>. Turns (x, y) by a direction in eighths: 0 leaves it, 2 gives
// (-y, x), 4 (-x, -y) and 6 (y, -x). Odd directions give (0, 0).
template <class T>
inline void CardinalRotateCoords(int direction, T &x, T &y)
{
    T x0 = x;
    T y0 = y;
    y = 0;
    x = 0;
    switch (direction & 7) {
    case 0:
        x = x0;
        y = y0;
        break;
    case 2:
        y = x0;
        x = -y0;
        break;
    case 4:
        x = -x0;
        y = -y0;
        break;
    case 6:
        x = y0;
        y = -x0;
        break;
    }
}

// A multi-tile object: one of these for each tile, in a list from the first part.
class cXMTObject : public cXObject {
public:
    cXMTObject *mNextPart;  // 0x13c
    cXMTObject *mFirstPart; // 0x140
    int mPartPos[3];        // 0x144  x, y and the third coordinate of this part
    int mPartOffset[3];     // 0x150  AssignOffsets: from the first part, turned by its direction

    // Declared first so that GCC 2.95 emits the vtable (0x4BBD40) with this function, which
    // src/ does not define yet, and not with ReconType: the destructor refers to the game's
    // copy. Overrides keep their base slots whatever their order here.
    virtual int CanPlace(const FTilePt &tile, int level, cXObject *object, int slot); // 0x1FFDD8
    cXMTObject(class ObjSelector *selector, cXMTObject *leader, class ObjectModule *module); // 0x2500B0
    virtual ~cXMTObject();                                  // 0x250120
    virtual void Initialize();                              // 0x250168
    virtual void PostLoad(int version, Globs::TransitionType type); // 0x2505F8
    virtual void Pickup();                                  // 0x250260
    // Overrides not written yet, declared for the vtable check.
    virtual IBaseSimInstance *GetISimInstance();            // 0x1FF928
    virtual void Reset(bool a);                             // 0x2504F0
    virtual void Turn(int a);                               // 0x1FFA68
    virtual void Place(const FTilePt &tile, int level, cXObject *object, int slot);        // 0x2000A0
    virtual int UserCanPlace(const FTilePt &tile, int level, cXObject *object, int slot);  // 0x200290
    virtual void UserPlace(const FTilePt &tile, int level, cXObject *object, int slot);    // 0x2502F8
    virtual void UserPickup(bool a);                        // 0x2003A0
    virtual void ReconStream(ReconBuffer *buffer, int a, bool b); // 0x2004D8
    virtual u32 ReconType();
    virtual void AssignOffsets();
    virtual FTilePt GetAverageLocation() const;
    virtual cXObject *GetAnchorTile();
    // Overrides of cXObject's: each asks every part.
    virtual int UserCanPickup();
    virtual int UserCanDelete();
    virtual int IsPartOfMe(cXObject *object);
    virtual void GetNumTiles(int &width, int &height);
    // Wii: IsDynamic, whether the object has entry point 8.
    int IsDynamic();
    // Its body, for KillQueueFlush, which inlines it. Defined in ObjectModule.cpp
    // and cXMTObject.cpp.
    inline int IsDynamicInline();
    void RemoveFromChain();   // 0x2501E8, Wii order and body
    inline void RemoveFromChainInline(); // its body, in cXMTObject.cpp
    void RemoveFromDynamic(); // 0x200818
    void MergeInPlace();      // 0x200B20
    // The other object's parts join this one's.
    void MergeDynamic(cXMTObject *other); // 0x200620
    // Runs entry point 8 with a bit for each direction that has a part of this object.
    void UpdateDynAdjacency(); // 0x200900
    void UpdateAllAdjacecy();  // 0x2506A0, Wii's spelling; every part, when this one is in the world

    cXMTObject *GetFirstMultiTileObject() { return mFirstPart ? mFirstPart : this; }
    cXMTObject *GetNextMultiTileObject() { return mNextPart; }
    // Wii: SetLeader, joins the end of the leader's list. The constructor calls it; ReconStream
    // has it inline.
    void SetLeader(cXMTObject *leader); // 0x2501A8
    void SetLeaderInline(cXMTObject *leader)
    {
        mFirstPart = leader;
        mNextPart = 0;
        if (leader) {
            cXMTObject **link = &leader->mNextPart;
            while (*link)
                link = &(*link)->mNextPart;
            *link = this;
        }
    }
    // Wii: IsLeadObject, the part the others point at, or one with no first part.
    // The compare on the fall-through path and this on its left; written as one || the
    // whole caller changes.
    bool IsLeadObject()
    {
        if (mFirstPart != 0)
            return this == mFirstPart;
        return true;
    }
};

// Out of line once (cXMTObject.cpp, 0x2500B0) and inlined in ObjectModule::ConstructObject. A
// file that wants the body defines CXMTOBJECT_CTOR_INLINE before any include: inline in
// ObjectModule.cpp, empty in cXMTObject.cpp. Everyone else sees the declaration only.
#ifdef CXMTOBJECT_CTOR_INLINE
CXMTOBJECT_CTOR_INLINE cXMTObject::cXMTObject(ObjSelector *selector, cXMTObject *leader,
                                              ObjectModule *module)
    : cXObject(selector, module)
{
    mMTObject = this;
    SetLeader(leader);
    mPartOffset[2] = 0;
    mPartOffset[1] = 0;
    mPartOffset[0] = 0;
    mPartPos[2] = 0;
    mPartPos[1] = 0;
    mPartPos[0] = 0;
}
#endif

#endif
