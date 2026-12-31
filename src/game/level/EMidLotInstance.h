#ifndef GAME_LEVEL_EMIDLOTINSTANCE_H
#define GAME_LEVEL_EMIDLOTINSTANCE_H

#pragma interface

#include "common/types.h"
#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/EContainerStream.h"
#include "engine/resource/ERModel.h"
#include "game/animation/EParticleObj.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/WindTree.h"
#include "game/level/EBaseInstance.h"
#include "game/level/DigestGeomShaderPtr.h"
#include "game/level/InstanceData.h"

class ERC;
class ERCharacter;
class ERLevel;
class REffectsAttachment;
struct EAnimNote;
struct NLIteratorPtrType;
struct EOrderTableData;
class ISimInstance;
class cXObject;

// Wii: MidLotObject, the placed object a mid-lot instance draws. Only what decompiled code
// reads. EMidLotInstance::Init builds the matrix from the first three members.
struct MidLotObject {
    EVec3 mPosition;   // 0x00  Init: PostTranslate
    EVec3 mRotation;   // 0x0c  degrees in the file; Init turns them into radians in place
    EVec3 mScale;      // 0x18  Init: PreScale. TreeInstance's GetArea is x * y, GetLength z
    u32 mCharacterID;  // 0x24  0 for a model that doesn't animate. Name ours
    u32 mModelID;      // 0x28  Init copies it to the instance's mModelID. Name ours
    u32 mAnimID;       // 0x2c  SetupAnimation plays it on track 1. Name ours
    u32 mMagicCookie;  // 0x30  MagicCookieInit: type, subtype and a number in one word
    u32 field_0x34[2]; // 0x34  SequenceManager's constructor clears them

    // Wii: a function; inlined on PS2 (RainEffect's constructor).
    MidLotObject()
    {
        mCharacterID = 0;
        mModelID = 0;
        mAnimID = 0;
        mMagicCookie = 0;
        field_0x34[0] = 0;
        field_0x34[1] = 0;
    }
};

// Wii: EMidLotInstance, the instance that draws a mid-distance lot. PS2 vtable 0x4B3318. The
// Wii's order of slots holds, with DrawShadow first. PS2 offsets are the Wii's to 0x1C (the
// vtable pointer moves from the front to 0x14) and 4 more from the bounds on.
class EMidLotInstance : public EBaseInstance {
public:
    // Wii: the EAnimController inside the instance. Only the fields decompiled code reaches.
    struct AnimData {
        u8 pad_0x0[0x18];
        EMat4 *mNodeMatrices;    // 0x18
        u8 pad_0x1c[0x10];
        ERCharacter *mCharacter; // 0x2c
        u8 pad_0x30[0x30];
        f32 mModelScaler;        // 0x60  Wii: SetModelScaler
        u8 pad_0x64[0x4c];

        AnimData();
        ~AnimData() { ((EAnimController *)this)->~EAnimController(); }
        EAnimController *Controller() { return (EAnimController *)this; }
        void SetModelScaler(f32 scale) { mModelScaler = scale; }
    };
    // A digest of the model: BuildDigests makes one per mesh.
    typedef DigestGeomShaderPtr Digest;

    int mInstanceFlags;          // 0x18   Wii too: GetInstanceFlags
    InstanceData mData;          // 0x1c   Wii too: GetInstanceData
    EMat4 mMatrix;               // 0x240
    EMat4 mTranslation;          // 0x280  the position alone
    AnimData mAnim;              // 0x2c0
    MidLotObject *mObject;       // 0x370  Wii +0x36C, the constructor's first argument
    int mObjectType;             // 0x374  Wii +0x370, eMidLotObjectType
    int mObjectSubType;          // 0x378  Wii +0x374: a tree's or branch's style. Name ours
    int mObjectNumber;           // 0x37c  the cookie's high half. Name ours
    int mMatsInDLs;              // 0x380  Wii +0x37C: ERModel::AreMatsInDLs
    u32 mHidden;                 // 0x384  Wii +0x380, SetVisible (inlined): CasSimRenderer::SetProp
                                 //        stores 1 to hide a prop; VisibilityTest then returns 1 at once
    EBound3 mBounds;             // 0x388  Wii +0x384: GetBounds
    ERLevel *mLevel;             // 0x3a0  Wii +0x39C: SetLevel
    u32 mLastNoteTime;           // 0x3a4  ProcessAnimationNotes: milliseconds into the animation.
                                 //        Name ours
    TNodeList<Effects::EParticleObj *> mParticles; // 0x3a8  Wii +0x3A4. Name ours
    int mAnimationFrozen;        // 0x3b4  Wii +0x3B0, a byte: FreezeAnimation. Name ours
    u8 pad_0x3b8[8];

    void *operator new(u32 size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }

    // Wii: eMidLotObjectType, what MidLotInstanceFactory picks a class by.
    enum eMidLotObjectType { kMidLotObject0 };

    EMidLotInstance(MidLotObject *object, eMidLotObjectType type);        // 0x182060
    virtual void DrawShadow(ELevelDrawData &data);                       // 0x182CB8
    virtual void DrawWithShadow(ELevelDrawData &data, EMat4 &mat, f32 c); // 0x182E08
    virtual int VisibilityTest(E3DWindow &window);                       // 0x195B88
    virtual const EBound3 *GetBounds() const;
    virtual void GetBoundSphere(EBoundSphere &sphere);
    virtual int GetInstanceFlags();
    virtual InstanceData *GetInstanceData();
    virtual ~EMidLotInstance();     // 0x1955A8
    virtual void Deallocate();      // 0x195CB0
    virtual void SafeDelete();      // 0x195D40
    virtual void Update();          // 0x195838
    virtual void DoAnimation();     // 0x182860
    virtual void Draw(ERC *rc);     // 0x182AB8
    virtual void Init();            // 0x182210
    virtual void SetupBounds();     // 0x195BC0
    virtual void SetupCharacter();  // 0x195768
    virtual void DrawDigest(ERC *rc, const DigestGeomShaderPtr *digest); // 0x195A60

    // Wii's names, inlined on PS2 (SequenceManager).
    void SetLevel(ERLevel *level) { mLevel = level; }
    EAnimController *GetAnimController() { return mAnim.Controller(); }
    EMat4 *GetDrawMatrix() { return &mMatrix; }
    void SetDrawMatrix(const EMat4 &mat) { mMatrix = mat; }

    void FreezeAnimation(); // 0x195CA0  CasSceneDefault::PlayClosingSequence calls it
    // Wii: EAnimController's GetNodeCount.
    static int GetNodeCount(ERCharacter *character)
    {
        const EAnimController::NodeInfo *info = (const EAnimController::NodeInfo *)character;
        return info ? info->GetSize() : 0;
    }
    void MagicCookieInit(u32 cookie); // 0x195670
    void SetupModel();                // 0x1956C8
    void SetupAnimation();            // 0x1957C0
    void BuildDigests();              // 0x182340
    void ProcessAnimationNotes();     // 0x182540
    // Wii's names. ProcessAnimationNotes passes a time of 0, and nothing uses it but as a volume.
    void HandleAnimationEvent(const EAnimNote &note, u32 volume); // 0x1958A8
    void HandleSoundEvent(const char *name, u32 volume);          // 0x195918
    void HandleEffectsEvent(const EAnimNote &note);               // 0x182710
    // Wii's name: the next particle effect made from `effect`, from `position` on.
    Effects::EParticleObj *FindMidLotParticleEffect(const REffectsAttachment *effect,
                                                    NLIteratorPtrType *&position); // 0x195948
    void LightingCalculation();       // 0x1831B8
    static EVec3 s_vDistantPointToForceSkySortOrder; // 0x50B9D8
    static void MidlotOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x182FB8
    void DrawSetup(ERC *rc, InstanceData *data);                                        // 0x195988
    void DrawDigests(ERC *rc, EOrderTableData &entry, bool sort, InstanceData *data);   // 0x182950
    void DrawFinish(ERC *rc);                                                           // 0x195AE8
};

// Wii: BranchInstance, a mid-lot instance of type 0 made from a MidLotObject. Its SetLevel is
// its own function on both builds (TreeBranchManager::SetLevel calls it); EMidLotInstance's is
// inline on Wii and stores the same field. PS2 vtable 0x4B3270.
class BranchInstance : public EMidLotInstance {
public:
    int mBranchStyle; // 0x3c0  Wii +0x3B4, WindTree::eBranchStyle
    u32 mBranchOrient; // 0x3c4  Wii +0x3B8: GetBranchOrient, one of 36 directions (WindTree::eBranchOrientation)

    BranchInstance(MidLotObject *object); // Wii
    virtual int VisibilityTest(E3DWindow &window); // 0x17C590
    virtual ~BranchInstance();                     // 0x1924F0
    virtual void Init();                           // 0x192480
    virtual void SetupCharacter();                 // 0x192638
    virtual void DrawDigest(ERC *rc, const DigestGeomShaderPtr *digest);               // 0x1927E0
    virtual void Draw(ERC *rc, const class TreeInstance *tree, InstanceData *data);    // 0x1926E0
    virtual void Draw(ERC *rc, const ISimInstance *instance, InstanceData *data);      // 0x192858

    void SetLevel(ERLevel *level);
    void UpdateDrawRotation(EVec3 &rotation); // 0x1925F0
    void RegisterBranchInstance();            // 0x192698
    void UpdateDrawPosition(EVec3 &offset);   // 0x192550
    inline void UpdateDrawPositionInline(EVec3 &offset);
    static void BranchMidOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x17C1F8
    static void BranchSimOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x17C3B8
};

// Wii: TreeInstance. PS2 vtable 0x4B31D8.
class TreeInstance : public EMidLotInstance {
public:
    int mBranchStyle; // 0x3c0  Wii +0x3B4: the constructor stores the WindTree type
    int mStyle;       // 0x3c4  RegisterBranchStyle sets it: how TreeBranchManager::Draw draws the branches

    TreeInstance(WindTree::eTreeType type, MidLotObject *object); // 0x197270
    virtual ~TreeInstance();       // 0x18CC78
    virtual void Init();           // 0x1972C0
    virtual void SetupCharacter(); // 0x1972E0

    f32 GetLength() const;
    f32 GetArea() const;
    EVec3 GetTreeTipPos();               // 0x18CD60
    void RegisterTreeInstance();         // 0x1973C0
    void RegisterBranchStyle(int style); // 0x197400
};

// Wii: WallPostInstance, a fence or wall post. PS2 vtable 0x4B28D0.
class WallPostInstance : public EMidLotInstance {
public:
    MidLotObject mPost; // 0x3c0  the object it draws, its own. Names ours
    cXObject *mOwner;   // 0x3fc  the wall, door or roof it stands for; 0 marks it for removal
    int mHeight;        // 0x400  Wii: GetHeight, a WallPostCollection::PostHeight
    int mStyle;         // 0x404  Wii: GetStyle and SetStyle, a PostStyle

    // Wii: PostHeight, PostStyle and the level.
    WallPostInstance(int height, int style, ERLevel *level)
        : EMidLotInstance(&mPost, kMidLotObject0)
    {
        mHeight = height;
        mStyle = style;
        mLevel = level;
    }
    virtual int VisibilityTest(E3DWindow &window); // 0x197540
    virtual ~WallPostInstance();                   // 0x1921E8
};

#endif
