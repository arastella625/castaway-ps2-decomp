#ifndef GAME_ISIMSOBJECTMODEL_H
#define GAME_ISIMSOBJECTMODEL_H

#pragma interface

#include "common/types.h"
#include "base/core/EContainerStream.h"
#include "base/core/TArray.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/Vector.h"
#include "common/eastl.h"
#include "game/ISimInstance.h"
#include "game/animation/SAnimator2.h"

class EIWallPart;
namespace Effects { class EParticleObj; }
class cXObject;

// Wii: ObjAnimDef, one graphic of an object's definition: 0x20 bytes. The Wii has names for
// GetGraphic and GetAnimationID; the others are ours.
struct ObjAnimDef {
    u32 mModelID;     // 0x00  UpdateModel
    u32 mEffectID;    // 0x04  Wii: GetEffectAttachmentId
    u32 mAnimationID; // 0x08
    u32 mOldShaderID; // 0x0c  UpdateShader swaps this one for the next
    u32 mNewShaderID; // 0x10
    int mBulbOn;      // 0x14  UpdateBulb
    int mGraphic;     // 0x18  the object's variable 0; -1 when the list is in order
    u32 field_0x1c;   // 0x1c

    void SetModelID(u32 id) { mModelID = id; }
    void SetAnimationID(u32 id) { mAnimationID = id; }
};

// The light a definition gives an object (InitBulb). Names ours.
struct ObjBulbDef {
    int mType;          // 0x00  0 a point light, 1 a spotlight
    u8 mRed;            // 0x04
    u8 mGreen;          // 0x05
    u8 mBlue;           // 0x06
    u8 pad_0x7[5];
    EVec3 mPos;         // 0x0c  both in the model's space
    EVec3 mDir;         // 0x18
    f32 mInnerAngle;    // 0x24  in degrees, a spotlight's
    f32 mOuterAngle;    // 0x28
    f32 mFalloffStart;  // 0x2c
    f32 mFalloffEnd;    // 0x30
};

// An object definition's list of graphics, with what follows it: two bytes that choose the
// model's class (EIObjectMan::AllocSimsObjectInstance). Names ours, from what they choose.
struct ObjAnimDefList : public VECTOR<ObjAnimDef> {
    u8 field_0x4;        // 0x04
    u8 mIsWallObject;    // 0x05
    u8 mIsCounterObject; // 0x06
    u8 pad_0x7[5];
    u8 field_0xc;        // 0x0c  InitBulb: the bulb's light knows the model
    u8 pad_0xd[0x13];
    int field_0x20;      // 0x20  ApplyMatrix: the model's bounds follow the object
    u8 pad_0x24[0x10];
    ObjBulbDef *mBulb;   // 0x34
};

// Wii: SimsObjAnimDef, what the model shows now, with the same accessors.
struct SimsObjAnimDef {
    u32 mModelID;     // 0x00
    u32 mEffectID;    // 0x04
    u32 mAnimationID; // 0x08
    u32 mOldShaderID; // 0x0c
    u32 mNewShaderID; // 0x10
    int mBulbOn;      // 0x14  1 for on

    // Wii's names. The Wii calls these.
    u32 GetEffectAttachmentId() const { return mEffectID; }
    void SetEffectAttachmentId(u32 id) { mEffectID = id; }
    u32 GetModelID() const { return mModelID; }
    void SetModelID(u32 id) { mModelID = id; }
    u32 GetShaderID() const { return mNewShaderID; }
    void SetShaderID(u32 id) { mNewShaderID = id; }
    void SetSearchShaderID(u32 id) { mOldShaderID = id; }
    u32 GetAnimationID() const { return mAnimationID; }
    void SetAnimationID(u32 id) { mAnimationID = id; }
    int GetLight() const { return mBulbOn; }
    void SetLight(int on) { mBulbOn = on; }
};

// Each of the object models has its own copy of this operator, which PS2 also inlines.
// ISimsObjectModelType.cpp has the out-of-line copies.
#ifdef ISIMSOBJECTMODEL_DEFINES_INLINES
#define OBJECT_MODEL_NEW void *operator new(unsigned int size);
#else
#define OBJECT_MODEL_NEW                                               \
    void *operator new(unsigned int size)                              \
    {                                                                  \
        void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); \
        memset(block, 0, size);                                        \
        return block;                                                  \
    }
#endif

// Wii: ISimsObjectModel (game/unity), the model of a simulator object on the lot. PS2 vtables
// 0x4DAE50, 0x4DADD0 and 0x4DAE18 (the constructor at 0x330070 stores all three). PS2 offsets are
// the Wii's plus 0x24 from 0x390 to 0x4F0, then 0x2C.
class ISimsObjectModel : public ISimInstance {
public:
    class EHouse *mHouse;            // 0x4f0  Wii +0x4C4: Create. Name ours
    // Wii: bits of one word too (+0x4C8), counted from the other end there.
    u32 field_0x4f4_0 : 1;           // 0x4f4  bit 0: UpdateTracks, while the animation runs without drawing
    u32 mParticlesOff : 1;           //        bit 1: animEventHandler, set when an effect is taken away. Name ours
    u32 mOutside : 1;                //        bit 2: ApplyMatrix, the object isn't in a room. Name ours
    u32 mNoHeightOffset : 1;         //        bit 3: GetHeightOffset gives 0. Name ours
    u32 field_0x4f4_4 : 1;
    u32 field_0x4f4_5 : 27;
    int field_0x4f8;                 // 0x4f8  the constructor sets 0, 1, 0, 1, 0 (Wii +0x4CC)
    int field_0x4fc;                 // 0x4fc
    int field_0x500;                 // 0x500
    int field_0x504;                 // 0x504
    int field_0x508;                 // 0x508
    u32 mAnimState;                  // 0x50c  Wii +0x4E0: the object's graphic, its variable 0. Name ours
    int mAnimMode;                   // 0x510  Wii +0x4E4: 0 not animated, 1 playing, 2 blending. Name ours
    f32 field_0x514;                 // 0x514  Wii +0x4E8: below 0.24 UpdateTracks enables the animation
    f32 mRotation;                   // 0x518  SetObjOrient: the direction in radians. Name ours
    f32 field_0x51c;                 // 0x51c  Wii +0x4F0: 60 from the constructor
    int field_0x520;                 // 0x520
    EVec3 mWorldPos;                 // 0x524  Wii +0x4F8: ApplyMatrix, the matrix's last row. Name ours
    u8 pad_0x530[0xc];
    class EResource *mShader;        // 0x53c  Wii +0x510: ChageShader holds the shader. Name ours
    SimsObjAnimDef mAnimDef;         // 0x540  Wii +0x514. Name ours
    u8 pad_0x558[0x8];
    TNodeList<Effects::EParticleObj *> mParticles; // 0x560  Wii +0x534. Name ours
    ISimInstance *mShadow;           // 0x56c  Wii +0x540: GetShadow
    TNodeList<ISimInstance *> mSubModels; // 0x570  Wii +0x544: InsertSubModelsInHouse. Name ours
    EIWallPart *mWall;               // 0x57c  Wii +0x550: a portal's wall, found by
                                     //        SetWallForPortal. Name ours
    class EILight *mBulb;            // 0x580  Wii +0x554: InitBulb. Name ours
    TArray<class EILight *, TArrayDefaultAllocator> mPointLights; // 0x584  Wii +0x558: AnimateLights, the model file's lights. Name ours
    f32 mRotationAngle;              // 0x590  Wii +0x564: ApplyMatrix's rotation and scale. Names ours
    EVec3 field_0x594;               // 0x594  Wii +0x568: 0 from the constructor
    EVec3 mScale;                    // 0x5a0  Wii +0x574
    f32 mAnimTime;                   // 0x5ac  Wii +0x580: ProcessPropertyEventTags, the part of a millisecond left over. Name ours
    int mNextNote;                   // 0x5b0  Wii +0x584: where in the clip its notes are read from, in milliseconds. Name ours
    int field_0x5b4;                 // 0x5b4  Wii +0x588, a byte
    int mReplayNotes;                // 0x5b8  Wii +0x589, a byte: the notes play again when the clip does. Name ours
    int field_0x5bc;                 // 0x5bc  Wii +0x58A, a byte: set, the clip's sounds don't play
    int field_0x5c0;                 // 0x5c0  Wii +0x58B, a byte
    eastl::vector<int, eastl::allocator> mEvents;      // 0x5c4  Wii +0x58C: the numbers of the clip's notes of type 6. Name ours
    u32 mPreloadAnim;                // 0x5d4  Wii +0x59C: PreloadAnimation's pending clip. Name ours
    u32 field_0x5d8;                 // 0x5d8  Wii +0x5A0
    int field_0x5dc;                 // 0x5dc  Wii +0x5A4 and +0x5A5, bytes
    int field_0x5e0;                 // 0x5e0
    int field_0x5e4;                 // 0x5e4  Wii +0x5A8: -1 from the constructor
    class ERModel *mCursorModel;     // 0x5e8  DrawCursorHighLight's, and the time it has shown. Names ours
    f32 mCursorTime;                 // 0x5ec

    static class ERShader *m_pWhiteShader; // 0x49ADD8  Wii's name

    ISimsObjectModel(); // 0x330070
    OBJECT_MODEL_NEW // 0x346AF0
    void *operator new(unsigned int size, void *where); // 0x346B50

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                         // 0x3469E8
    static void Construct(ISimsObjectModel *object); // 0x346A10
    static void Destruct(ISimsObjectModel *object);  // 0x346A38

    static ETypeInfo m_typeInfo; // 0x5B8CA8

    virtual void SafeDelete();                       // 0x346A58
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x346A90
    virtual const char *GetTypeName() const;         // 0x346AA0
    virtual u32 GetTypeKey() const;                  // 0x346AB0
    virtual u16 GetTypeVersion() const;              // 0x346AC0
    virtual ~ISimsObjectModel();                     // 0x330240
    virtual void Update();                           // 0x330998
    virtual void DoAnimation();                      // 0x3337D8
    virtual void DoLightingCalculation();            // 0x332F80
    virtual int VisibilityTest(E3DWindow &window);   // 0x333640
    virtual void Draw(ELevelDrawData &data);         // 0x333970
    virtual void DrawAsShadow(ELevelDrawData &data); // 0x333FD8
    virtual void Create(cXObject *object, class EHouse *house); // 0x34C978
    virtual void CreateShadow();                     // 0x34C7E0
    virtual void InsertSubModelsInHouse(ERLevel *level);   // 0x34C340
    virtual void RemoveSubModelsFromHouse(ERLevel *level); // 0x34C4D8
    virtual void PropigateFlagsToSubModels();        // 0x34C390
    virtual ISimInstance *GetShadow();               // 0x346B58
    virtual void CleanupStuff(ERLevel *level);       // 0x330550
    virtual void SetOutOfWorld();                    // 0x34C8B8
    virtual void StartBurp();                        // 0x34C8C0
    virtual int GetTreeType();                       // 0x34CA38
    virtual bool IsMultiTilePart();                  // 0x34D028
    virtual void OrentSubObject();                   // 0x334B80

    // Wii's names.
    class AnimRef *GetAnimRefByIndex(s16 index, bool a); // 0x334348
    long PreloadAnimation(s16 index);                    // 0x332B30
    long TryAnimateObject(s16 index, s16 *tag);          // 0x332840
    s16 GetAdjacentRoom(bool refresh); // 0x34C740
    void UpdateAnimController();       // 0x34C8C8
    void SetWallForPortal();           // 0x332560
    void SetInitalObjectState();       // 0x334A48
    const ObjAnimDef *GetAnimDef(int graphic, bool warn); // 0x334530
    f32 GetHeightOffset();             // 0x330470
    void UpdateAnim(const struct ObjAnimDef *def); // 0x34C4B8
    void UpdateTracks();               // 0x331E20
    bool ShouldPlaceOnTerrain();       // 0x333520
    bool ShouldPlaceOnWaterSurface();
    bool IsVisible();
    void CalcOrient();                 // 0x34C820
    void SetObjOrient();               // 0x34CA68  IBaseSimInstance's slot
    void DrawCursorHighLight(ERC *rc, EVec3 &pos, bool selected); // 0x337028  Wii's name
    void AnimateLights();              // 0x334188
    void SetSOMModel(u32 id);          // 0x331CD8
    void ChageShader(u32 oldShader, u32 newShader); // 0x34C598, the Wii's spelling
    // Inlined on PS2.
    void UpdateModel(const ObjAnimDef *def)
    {
        if (mAnimDef.GetModelID() != def->mModelID) {
            mAnimDef.SetModelID(def->mModelID);
            if (mAnimDef.GetModelID())
                SetSOMModel(mAnimDef.GetModelID());
        }
    }
    void UpdateShader(const ObjAnimDef *def)
    {
        if (mAnimDef.GetShaderID() != def->mNewShaderID && def->mNewShaderID) {
            mAnimDef.SetShaderID(def->mNewShaderID);
            mAnimDef.SetSearchShaderID(def->mOldShaderID);
            ChageShader(def->mOldShaderID, def->mNewShaderID);
        }
    }
    inline void UpdateBulb(const ObjAnimDef *def);
    void SetupCharacter();             // 0x331628
    // Wii's names, the clip's notes.
    int processAnimEvents(const class ERAnim *anim, int time, int elapsed, bool backwards); // 0x334610
    bool animEventHandler(const class ERAnim *anim, const struct EAnimNote &note, int index, int early); // 0x3347E8
    void InitBulb();                   // 0x331848
    void DeleteNonContinualParticleEffects();  // 0x331570
    void UpdateParticle(const ObjAnimDef *def); // 0x331488
    void UpdateAnimTrack(const ObjAnimDef *def, bool restart); // 0x331F90
    void BlendHighlights(class ELights *lights, bool *highlighted); // 0x332C40
    // Wii's names; inlined on PS2 in UpdateAnimTrack.
    inline bool ShouldAnimStartBlendIn(u32 id);
    inline bool ShouldAnimStartImmediate(u32 id);
    inline bool ShouldKillAllAnimTracks(u32 id);
    inline void AnimStartBlendIn(u32 id, f32 time);
    inline void AnimStartImmediate(u32 id, f32 time);
    inline void KillAllAnimTracks();
    inline void StartNewAnimTrack(const ObjAnimDef *def, bool restart);
    inline void ProcessPropertyEventTags(const ObjAnimDef *def, f32 speed);
    void ApplyMatrix(f32 rotation, const EVec3 &pos, const EVec3 &scale); // 0x3361C0
};

// Wii: a window, door or wall hanging. Only what decompiled code calls.
class ISimsWallObjectModel : public ISimsObjectModel {
public:
#ifdef ISIMSOBJECTMODEL_DEFINES_INLINES
    ISimsWallObjectModel(); // 0x34CB78
#else
    ISimsWallObjectModel() {}
#endif
    OBJECT_MODEL_NEW // 0x346C70
    void *operator new(unsigned int size, void *where); // 0x346CD0

    static ETypeInfo m_typeInfo; // 0x5B9098
    static EStorable *New(); // 0x346B68
    static void Construct(ISimsWallObjectModel *object); // 0x346B90
    static void Destruct(ISimsWallObjectModel *object); // 0x346BB8

    virtual void SafeDelete(); // 0x346BD8
    virtual const ETypeInfo *GetTypeInfo() const; // 0x346C10
    virtual const char *GetTypeName() const; // 0x346C20
    virtual u32 GetTypeKey() const; // 0x346C30
    virtual u16 GetTypeVersion() const; // 0x346C40
    virtual void CreateShadow(); // 0x34CC40, empty
    virtual ~ISimsWallObjectModel(); // 0x34CBC8
    virtual void Create(cXObject *object, class EHouse *house); // 0x34CC48
    void SetObjOrient();                                        // 0x334CD0  IBaseSimInstance's slot
};

// Wii: an object of several tiles, whose lead tile has the model.
class ISimsMultiTileObjectModel : public ISimsObjectModel {
public:
#ifdef ISIMSOBJECTMODEL_DEFINES_INLINES
    ISimsMultiTileObjectModel(); // 0x34CCA8
#else
    ISimsMultiTileObjectModel() {}
#endif
    OBJECT_MODEL_NEW // 0x346DE0
    void *operator new(unsigned int size, void *where); // 0x346E40

    static ETypeInfo m_typeInfo; // 0x5B90C0
    static EStorable *New(); // 0x346CD8
    static void Construct(ISimsMultiTileObjectModel *object); // 0x346D00
    static void Destruct(ISimsMultiTileObjectModel *object); // 0x346D28

    virtual void SafeDelete(); // 0x346D48
    virtual const ETypeInfo *GetTypeInfo() const; // 0x346D80
    virtual const char *GetTypeName() const; // 0x346D90
    virtual u32 GetTypeKey() const; // 0x346DA0
    virtual u16 GetTypeVersion() const; // 0x346DB0
    virtual ~ISimsMultiTileObjectModel(); // 0x34CCF8
    virtual void Create(cXObject *object, class EHouse *house); // 0x34CD70
    void SetObjOrient();                                        // 0x335368  IBaseSimInstance's slot
};

// Wii: a tree or a bush. Only what decompiled code calls.
class IShrubObject : public ISimsObjectModel {
public:
#ifdef ISIMSOBJECTMODEL_DEFINES_INLINES
    IShrubObject(); // 0x34CF08
#else
    IShrubObject() {}
#endif
    OBJECT_MODEL_NEW // 0x3470C0
    void *operator new(unsigned int size, void *where); // 0x347120

    static ETypeInfo m_typeInfo; // 0x5B9110
    static EStorable *New(); // 0x346FB8
    static void Construct(IShrubObject *object); // 0x346FE0
    static void Destruct(IShrubObject *object); // 0x347008

    virtual void SafeDelete(); // 0x347028
    virtual const ETypeInfo *GetTypeInfo() const; // 0x347060
    virtual const char *GetTypeName() const; // 0x347070
    virtual u32 GetTypeKey() const; // 0x347080
    virtual u16 GetTypeVersion() const; // 0x347090
    virtual ~IShrubObject(); // 0x34CF58
    virtual void Create(cXObject *object, class EHouse *house); // 0x34CFD0
    void SetObjOrient();                                        // 0x335CA8  IBaseSimInstance's slot
};

// Wii: a sink or a stove in a counter. Only what decompiled code calls.
class ISimsCounterTopObject : public ISimsObjectModel {
public:
#ifdef ISIMSOBJECTMODEL_DEFINES_INLINES
    ISimsCounterTopObject(); // 0x34CDD0
#else
    ISimsCounterTopObject() {}
#endif
    OBJECT_MODEL_NEW // 0x346F50
    void *operator new(unsigned int size, void *where); // 0x346FB0

    static ETypeInfo m_typeInfo; // 0x5B90E8
    static EStorable *New(); // 0x346E48
    static void Construct(ISimsCounterTopObject *object); // 0x346E70
    static void Destruct(ISimsCounterTopObject *object); // 0x346E98

    virtual void SafeDelete(); // 0x346EB8
    virtual const ETypeInfo *GetTypeInfo() const; // 0x346EF0
    virtual const char *GetTypeName() const; // 0x346F00
    virtual u32 GetTypeKey() const; // 0x346F10
    virtual u16 GetTypeVersion() const; // 0x346F20
    virtual ~ISimsCounterTopObject(); // 0x34CE20
    virtual void Create(cXObject *object, class EHouse *house); // 0x34CE98
    static bool IsSinkId(cXObject *object); // 0x34CED0
    void SetObjOrient();                    // 0x3357C0  IBaseSimInstance's slot
};

#endif
