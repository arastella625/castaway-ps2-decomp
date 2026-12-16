#include "game/cas/CasSimRenderer.h"

#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/EGraphics.h"
#include "engine/resource/ERAnim.h"
#include "game/animation/EAnimManager.h"
#include "game/animation/EffectsAttachment.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimModelTSC6.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/SoundPlayer.h"

// Wii: ESimsDataManager, which runs work on the data thread.
class ESimsDataManager {
public:
    void FlushCommands(); // 0x347498
};
extern ESimsDataManager _simsdataman;

extern const f32 kCASandCAPSpeed; // 1.0; the name is ours

inline void cSimulator::SetSpeedForCASandCAP()
{
    field_0x98 = kCASandCAPSpeed;
}

inline CasListener::~CasListener()
{
}

CasSimRenderer::CasSimRenderer(int id, bool inFamilyScreens)
    : mBaseOrient(0), field_0xbc(0.0f), field_0xc0(0), mModel(0), field_0xc8(0), mProp(0), mPropBone(0),
      field_0xd4(0.0f, 0.0f, 0.0f), field_0xe0(1.0f, 1.0f, 1.0f), mPendingAnim(0), field_0xf0(0.0f),
      mRotation(0.0f), mFaceImage(0), mPositionNum(0), mMorphRegion((Sim::eMorphTargetRegion)9),
      mId(id), mAnimations(s_nCasFemaleSimAnimations), mIdleAnimation(0), field_0x110(0), mFocus(0),
      mQueuedCount(0), mClothingChange(-1), mAnimationsFrozen(0)
{
    mFlags.bits = 0;
    mFlags.setFlag(0, inFamilyScreens);
    mFlags.setFlag(2, true);
    mFlags.setFlag(3, true);
    mBaseOrient = (EMat4 *)MainHeap()->MallocAlignedWrapper(sizeof(EMat4), 16, 0, 0);
    mModel = new SimModelTSC6;
    mModel->Reset();
    if (mFlags[0])
        mIdleAnimation = mAnimations[34];
    else
        mIdleAnimation = mAnimations[0];
    GetSimulator()->SetSpeedForCASandCAP();
}

// Flag 4 leaves the model to whoever took it.
CasSimRenderer::~CasSimRenderer()
{
    if (HasQueuedOperation())
        _simsdataman.FlushCommands();
    _pGfx->Flush();
    GetSimulator()->UpdateSpeed();
    MainHeap()->Free(mBaseOrient);
    DESTROY_GFX(mFaceImage);
    if (field_0xc8) {
        field_0xc8->DelRef();
        field_0xc8 = 0;
    }
    if (mPendingAnim) {
        _animman.DelRefAsync(mPendingAnim, (EResourceManager::DelRefMode)1);
        mPendingAnim = 0;
    }
    if (mModel && !mFlags[4]) {
        delete mModel;
        mModel = 0;
    }
}

// Plays the first sound a clip has between two of its times, in milliseconds. A sound starts
// 400 ms ahead of its event, and PlayBySource is told when that is before the clip starts.
void CasSimRenderer::processEvents(u32 anim, int from, int count)
{
    const ERAnim *clip = (const ERAnim *)_animman.GetRef(anim);
    int size = 0;
    const AnimNotes *notes = 0;
    if (clip) {
        size = GetNotes(clip)->mSize;
        notes = GetNotes(clip);
    }
    for (int i = 0; i < size; i++) {
        int lead = 0;
        if ((*notes)[i].mType == 5)
            lead = 400;
        int time = (*notes)[i].field_0x0 - lead;
        int early = 0;
        if (time < 0) {
            early = time;
            time = 0;
        }
        if (time >= from && (count < 0 || time < from + count)) {
            if ((*notes)[i].mType == 5)
                GetSoundPlayer()->PlayBySource((*notes)[i].mText.c_str(), 0, early, false);
            break;
        }
    }
}

// Counts the clip's time in whole milliseconds, keeping the rest, and starts again at 0 when a
// looping clip ends.
void CasSimRenderer::DoSoundEvents(f32 dt)
{
    u32 anim = mAnimController.GetTrackAnimId((eTrackFlags)1);
    int last = 0;
    const ERAnim *clip = (const ERAnim *)_animman.GetRef(anim);
    if (clip)
        last = *(const int *)clip->pad_0x14;
    field_0xbc += dt * 1000.0f;
    int count = (int)field_0xbc;
    field_0xbc -= count;
    if (count) {
        processEvents(anim, field_0xc0, count);
        field_0xc0 += count;
    }
    if (mAnimController.ExecutingTrackIsLooping() && field_0xc0 > last) {
        count = field_0xc0 + count - last;
        field_0xc0 = 0;
        field_0xbc = count;
        processEvents(anim, 0, count);
    }
}
