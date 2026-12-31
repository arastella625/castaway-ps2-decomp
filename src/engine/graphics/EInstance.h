#ifndef ENGINE_GRAPHICS_EINSTANCE_H
#define ENGINE_GRAPHICS_EINSTANCE_H

#pragma interface

#include "common/types.h"
#include "common/EBound3.h"
#include "common/EVec3.h"
#include "game/level/EBaseInstance.h"
#include "game/level/EStorable.h"

class EBoundTreeNode;
class EIStaticSubModel;
class ERC;
class ERLevel;
class ELights;
struct ERedBlackTreeNode;

// Wii: EInstance, the base of the things the renderer draws: an EStorable, so the engine can
// stream it, and an EBaseInstance, so a level can draw it. PS2 vtables 0x4B3548 (EStorable's
// part, at 0) and 0x4B3500 (EBaseInstance's, whose pointer is at 4 + 0x14 = 0x18). The slots of
// both are the Wii's, one for one. A function that overrides one of EBaseInstance's has its slot
// in the second table only, with a delta of -4 back to the instance.
//
// The Wii's bytes are words here, so offsets run ahead of the Wii's by 8 from 0x2C on.
class EInstance : public EStorable, public EBaseInstance {
public:
    // The value names are ours, from the subclass that returns each.
    enum InstType {
        INST_TYPE_NONE = 0,          // EInstance::GetInstName
        INST_TYPE_FLOOR = 2,         // EIFloor::GetInstName
        INST_TYPE_STATIC_MODEL = 3,  // EIStaticModel::GetInstName
        INST_TYPE_SUB_MODEL = 4,     // EIStaticSubModel::GetInstName
        INST_TYPE_EMITTER = 5        // Emitter::GetInstName
    };
    // Who answers for the instance's location. The Wii's types, from RegisterThisSideFn.
    typedef void (*LocationFunc)(u32 data, bool reset, s16 &id, s16 &sub);
    typedef bool (*HiddenFunc)(u32 data);

    ERLevel *mLevel;             // 0x1c  Wii too: GetLevel
    int field_0x20;              // 0x20  Wii +0x20, a byte
    int mShadowInterpolated;     // 0x24  Wii +0x21, a byte: SetShadowInterpolated
    int mIsWall;                 // 0x28  Wii +0x22, a byte: IsWall
    int mPortalType;             // 0x2c  Wii +0x24: SetPortalType
    int mIsShadow;               // 0x30  Wii +0x28: IsShadow
    LocationFunc mThisSideFn;    // 0x34  Wii +0x2C: GetThisSideFn
    LocationFunc mOtherSideFn;   // 0x38  Wii +0x30: GetOtherSideFn
    u32 mOtherSideData;          // 0x3c  Wii +0x34: GetOtherSideData
    u32 mThisSideData;           // 0x40  Wii +0x38: GetThisSideData
    u32 mHiddenData;             // 0x44  Wii +0x3C: RegisterHiddenFn
    HiddenFunc mHiddenFn;        // 0x48  Wii +0x40: IsHidden calls it
    ERedBlackTreeNode *mUpdateNode; // 0x4c  Wii +0x44: ERLevel::RemoveInstance takes it out of the
                                 //       level's tree. Name ours
    EBoundTreeNode *mBoundNode;  // 0x50  Wii +0x48: Read and Write stream it. Name ours
    EBound3 mBounds;             // 0x54  Wii +0x4C: GetBounds
    int mRoom;                   // 0x6c  Wii +0x64: ERLevel::AddInstanceToRoom's slot, -1 for none.
                                 //       Name ours
    u32 mInstanceID;             // 0x70  Wii +0x68: the key in the level's hash table. Name ours
    u32 mInstanceFlags;          // 0x74  Wii +0x6C: GetInstanceFlags
    int field_0x78;              // 0x78  Wii +0x70
    int field_0x7c;              // 0x7c  Wii +0x74

    static ETypeInfo m_typeInfo; // 0x5B7F18

    // Wii: a function, inlined on PS2 (ISimsObjectModel::VisibilityTest).
    bool IsHidden() { return mHiddenFn ? mHiddenFn(mHiddenData) : false; }

    EInstance(); // 0x17C920  EHouse's constructor calls it

    virtual void SafeDelete();                       // 0x191478
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x1914B0
    virtual const char *GetTypeName() const;         // 0x1914C0
    virtual u32 GetTypeKey() const;                  // 0x1914D0
    virtual u16 GetTypeVersion() const;              // 0x1914E0
    virtual ~EInstance();                            // 0x193000
    virtual void Read(EStream &stream);              // 0x17CA18
    virtual void Write(EStream &stream);             // 0x193068
    virtual void Load(EFile &file);                  // 0x17CB68
    virtual void Init();                             // 0x191510
    virtual void Update();                           // 0x191518
    virtual void DoAnimation();                      // 0x191520
    virtual void DoLightingCalculation();            // 0x191528
    virtual int VisibilityTest(E3DWindow &window);   // 0x191530
    virtual void Draw(ELevelDrawData &data);         // 0x191538
    virtual void DrawShadow(ELevelDrawData &data);   // 0x191540
    virtual void DrawWireFrame(ERC *erc);            // 0x191548
    virtual void SetOrient(const EMat4 &orient);     // 0x191550
    virtual void RebuildShaders();                   // 0x191558
    virtual const char *GetInstName(InstType &type); // 0x191560, in game/level/EInstanceNames.cpp
    virtual int GetUpdatePriority();                 // 0x191570
    virtual void RegisterFloor();                    // 0x191578
    virtual void GetShadowCenter(EVec3 &center) const; // 0x1915A0
    virtual const EBound3 *GetBounds() const;        // 0x1915A8
    virtual void GetBoundSphere(EBoundSphere &sphere); // 0x193170
    virtual void ReadInstanceData(EStream &stream, bool b); // 0x1915B0
    virtual bool CanReloadInstanceData();            // 0x1915B8
    virtual ERLevel *GetLevel();                     // 0x1915C0
    virtual EInstance *GetOwner();                   // 0x1915C8
    virtual int GetNumRoomID();                      // 0x1915D0
    virtual int GetRoomID(u32 index);                // 0x1915D8
    virtual int GetInstanceFlags();                  // 0x1915E0
    virtual int GetSubModelId();                     // 0x1915E8
    virtual EIStaticSubModel *GetStaticSubModel();   // 0x1915F0
    virtual void GetVelocity(EVec3 &velocity);       // 0x1915F8
    virtual void GetPos(EVec3 &pos);                 // 0x191608
    virtual void GetOrient(EMat4 &orient);           // 0x191618
    virtual bool HasModifiableColor();               // 0x191638
    virtual void ModifyColor(u32 color);             // 0x191640
    virtual u32 GetModifiableColor(u32 index);       // 0x191648
    virtual void AddedToLevel(ERLevel *level);       // 0x191650
    virtual void AboutToBeRemovedFromLevel(ERLevel *level); // 0x191658
    virtual void RemovedFromLevel(ERLevel *level);   // 0x191660
    virtual bool HasInteractions();                  // 0x191670
    virtual void RealizeShaderTuning();              // 0x191678

    // Wii's name: takes itself out of the level it is in.
    void RemoveFromLevel(); // 0x193190
    void InsertInOrderTable(struct EOrderTableData &data); // 0x1931C8  Wii's name
    void SetBounds(const EBound3 &bounds); // 0x193108
    // Wii's names. Where a shadow falls at a place, from the lights that reach it; the weighted one
    // takes the tile's corners by their share.
    void ShadowDirAtPoint(const EVec3 &pos, EVec3 &dir, int room);         // 0x17CD08
    void ShadowDirAtPointWeighted(const EVec3 &pos, EVec3 &dir, int room); // 0x17D0A0
    void CalcShadowLight(EVec3 &dir, s16 room);                            // 0x17CEA8
    // The outside's lights at a place. Nothing reads the flags.
    void CalcLights(const EVec3 &pos, ELights &lights, bool, bool);        // 0x17D2A0

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                   // 0x191410
    static void Construct(EInstance *object);  // 0x191438
    static void Destruct(EInstance *object);   // 0x191458

    // Wii's names, inlined on PS2.
    void SetPortalType(int type) { mPortalType = type; }
    void GetLocationId(s16 &id, s16 &sub)
    {
        if (mThisSideFn)
            mThisSideFn(mThisSideData, 0, id, sub);
        else
            id = sub = 0;
    }
    void GetOtherSide(s16 &id, s16 &sub)
    {
        if (mOtherSideFn)
            mOtherSideFn(mOtherSideData, 0, id, sub);
        else
            id = sub = -1;
    }
    // Asks both sides again, and drops the answers.
    void ResetLocation()
    {
        s16 id;
        s16 sub;
        if (mThisSideFn)
            mThisSideFn(mThisSideData, 1, id, sub);
        else
            id = sub = 0;
        if (mOtherSideFn)
            mOtherSideFn(mOtherSideData, 1, id, sub);
    }
    void RegisterThisSideFn(u32 data, LocationFunc fn)
    {
        mThisSideData = data;
        mThisSideFn = fn;
    }
    void RegisterHiddenFn(u32 data, HiddenFunc fn)
    {
        mHiddenData = data;
        mHiddenFn = fn;
    }
    void RegisterOtherSideFn(u32 data, LocationFunc fn)
    {
        mOtherSideData = data;
        mOtherSideFn = fn;
    }
};
STATIC_ASSERT(EInstance_size, sizeof(EInstance) == 0x80);

// Wii: EIGameInstance, an EInstance with nothing of its own; EIStaticModel's base. PS2 vtable
// 0x4B33B0, with EInstance's own second table. New calls the constructor and Destruct the
// destructor, but EIStaticModel's (0x17E4B8, 0x193E10) contain them: the original defined them
// inline below the type-info functions.
class EIGameInstance : public EInstance {
public:
    static ETypeInfo m_typeInfo; // 0x5B8030

    EIGameInstance();                                // 0x192DA8

    virtual void SafeDelete();                       // 0x1916E8
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x191720
    virtual const char *GetTypeName() const;         // 0x191730
    virtual u32 GetTypeKey() const;                  // 0x191740
    virtual u16 GetTypeVersion() const;              // 0x191750
    virtual ~EIGameInstance();                       // 0x192DE8

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                       // 0x191680
    static void Construct(EIGameInstance *object); // 0x1916A8
    static void Destruct(EIGameInstance *object);  // 0x1916C8
};
STATIC_ASSERT(EIGameInstance_size, sizeof(EIGameInstance) == 0x80);

#endif
