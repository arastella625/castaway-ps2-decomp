#ifndef GAME_CAS_CASSIMRENDERER_H
#define GAME_CAS_CASSIMRENDERER_H

#pragma interface

#include "common/BitFlags.h"
#include "common/EVec3.h"
#include "common/types.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasSimDescription.h"

class EMidLotInstance;
class EResource;
class ERC;
class ETexture;
class SimModelTSC6;

// Wii: CasSimRenderer, one Sim drawn on a Create-a-Sim screen. PS2 vtable 0x4ACAE8. The offsets
// are the Wii's plus 4 from the controller on. Field names ours where no Wii accessor gives one.
class CasSimRenderer : public CasListener {
public:
    EMat4 *mBaseOrient;               // 0x08  from the main heap; Wii: SetBaseOrient
    EAnimController mAnimController;  // 0x0c
    u8 pad_0x88[0x34];                // 0x88  the rest of the controller
    f32 field_0xbc;                   // 0xbc
    int field_0xc0;                   // 0xc0  cleared when the track restarts
    SimModelTSC6 *mModel;             // 0xc4
    EResource *field_0xc8;            // 0xc8
    EMidLotInstance *mProp;           // 0xcc  Wii: SetProp
    u32 mPropBone;                    // 0xd0
    EVec3 field_0xd4;                 // 0xd4
    EVec3 field_0xe0;                 // 0xe0  starts at 1, 1, 1
    u32 mPendingAnim;                 // 0xec  CheckPending waits for it
    f32 field_0xf0;                   // 0xf0
    f32 mRotation;                    // 0xf4  Wii 0xF0 (SetCharacterRotation)
    ETexture *mFaceImage;             // 0xf8  Wii: SetFaceImage
    u32 mPositionNum;                 // 0xfc  Wii: SetPositionNum
    Sim::eMorphTargetRegion mMorphRegion; // 0x100  9 is none
    int mId;                          // 0x104  the slot, the same number the events carry
    const u32 *mAnimations;           // 0x108  one of the two tables below, by sex
    u32 mIdleAnimation;               // 0x10c  the table's entry for the part in focus
    int field_0x110;                  // 0x110
    int mFocus;                       // 0x114  from the last ChangeFocus event
    // Bit 0 in the family's screens, 2 fidget animations, 3 drawn, 5 and 6 from the focus, 11
    // the model has to be built, 12 with a new species, 13 new clothes wanted, 14 queued, 15
    // wait for the load.
    BitFlags<u32> mFlags;             // 0x118
    int mQueuedCount;                 // 0x11c  operations the data thread still has
    int mClothingChange;              // 0x120  -1 when there is none
    int mAnimationsFrozen;            // 0x124

    static CasSimRenderer *s_changingSim;         // 0x491EFC  the one whose clothes are being changed
    static const u32 s_nCasMaleSimAnimations[];   // 0x4A9EC8
    static const u32 s_nCasFemaleSimAnimations[]; // 0x4A9E28

    CasSimRenderer(int id, bool inFamilyScreens);                                        // 0x12F138
    virtual ~CasSimRenderer();                                                           // 0x12F2B8
    virtual void HandleEventChangeFocus(const CasEventChangeFocus &event);               // 0x130328
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter &event);       // 0x130038
    virtual void HandleEventInitCharacter(const CasEventInitCharacter &event);           // 0x12FF48
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter &event);         // 0x144F40
    virtual void HandleEventResetCharacterDraw(const CasEventResetCharacterDraw &event); // 0x12FFC0
    virtual void HandleEventSetMorphRegion(const CasEventSetMorphRegion &event);         // 0x144F70

    void SetupSim();                // 0x12FE48
    void processEvents(u32 anim, int from, int count); // 0x12F948
    void DoSoundEvents(f32 dt);     // 0x144B28
    void DrawFaceImage(ERC *erc);   // 0x12FA30
    void SetupSimCommon(bool newSpecies); // 0x12FC20  Wii's name
    void UpdateClothingChange();        // 0x130D10  Wii's names, both
    void SelectNextStandingAnimation(); // 0x130590
    void Update(f32 dt);            // 0x12F458
    void Draw(ERC *erc);            // 0x12F710
    static u32 GetNumAnimationsPerGender(); // 0x1451D0
    void PlayPersonalityAnim(s16 trait);    // 0x12FB30
    bool AllMorphDataDeallocated(); // 0x144AE8
    ETexture *CreateImage(Sim::eImageModelSetType models, u32 width, u32 height, u32 depth,
                          u32 background); // 0x144C68
    void SetBaseOrient(const EMat4 &orient);       // 0x144D60
    void SetProp(EMidLotInstance *prop, u32 bone); // 0x144D88
    void SetFaceImage(ETexture *image);            // 0x144DB0
    void GetBonePos(u32 bone, EVec3 &pos);         // 0x144E60
    void SetPositionNum(u32 position);             // 0x144EA8
    bool CheckPending();                           // 0x144EB8
    int HasQueuedOperation() const;               // 0x145060
    inline bool HasQueuedOperationInline() const;
    void UpdateQueuedOperation();                  // 0x145098
    bool StartClothingChange();                    // 0x1450F8
    void ProcessDataManagerCommand(int command);   // 0x145160
    void ChangeClothingOnOtherThread();            // 0x145188
    void FreezeSimAnimations(); // 0x1451C0
    SimModelTSC6 *GetSimModel() { return mModel; } // Wii's name
    void CharacterModelCached(); // 0x144AD8  Wii's name: the model now belongs to the cache
    void SetCharacterRotation(f32 rotation) { mRotation = rotation; }
    void SetUseFidgetAnimations(bool use) { mFlags.setFlag(2, use); }
    // Wii: a function, inlined on PS2 (CAFTarget::HandleCAS): clothes wanted, queued or a model
    // still to build.
    bool IsChangingClothes() const { return mFlags[14] || mFlags[13] || mFlags[11]; }
};

#endif
