#include "game/cas/CasSceneDefault.h"
#include "game/cas/CasSceneInline.h"
#include "engine/manager/EDatasetManager.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/cas/CAFTarget.h"
#include "game/cas/CasMediator.h"
#include "game/ui/targets/tsc6/CELTarget.h"
#include "game/level/EMidLotInstance.h"
#include "weather/WeatherManager.h"
#include "game/animation/SAnimator2.h"

const char *CasSceneDefault::GetSceneName() const
{
    return "default";
}

u32 CasSceneDefault::GetRoomModelId() const
{
    return CAS_DEFAULT_ROOM_ID;
}

int CasSceneDefault::GetRoomID() const
{
    return 0;
}

const char *CasSceneDefault::GetAmbientScoreName() const
{
    return "scoreCAS";
}

// Wii: the end of Create-a-Sim. It touches and releases the "openingsequence" dataset, starts
// the fade, makes a CELTarget if there is none, plays the shutter sound and freezes the Sims
// and the lot.
void CasSceneDefault::PlayClosingSequence()
{
    if (mClosing)
        return;
    _datasetman.AddRef("openingsequence", 0, 0);
    _datasetman.EResourceManager::DelRef("openingsequence", 1);
    field_0xf4 = 0.0f;
    mFader.FadeActivate();
    if (!mCELTarget) {
        mCELTarget = new CELTarget;
        mOwnsCELTarget = 1;
    }
    mClosing = 1;
    UIAUDIO::Instance()->PlaySound(kSnapShotSamples);
    CAFTarget *caf = mMediator->GetCAFTarget();
    if (caf)
        caf->FreezeSimAnimations();
    if (mMidLot)
        mMidLot->FreezeAnimation();
}

CasSceneDefault::CasSceneDefault()
    : field_0xb0(0), mMirror(0), mMidLot(0), field_0xbc(0), field_0xc0(0),
      field_0xc4(0), field_0xc8(0), field_0xcc(0), field_0xdc(0), field_0xe0(0), field_0xe4(0),
      field_0xe8(0), mClosing(0), mSnapShot(0), field_0xf4(0.0f), mCELTarget(0),
      mOwnsCELTarget(0), mPaused(0)
{
    if (_globals.mDisableSlideShow)
        mSnapShot = 5;
    memset(field_0xd0, 0, sizeof(field_0xd0));
}

CasSceneDefault::~CasSceneDefault()
{
    RELEASE_RESOURCE(field_0xb0);
    delete mMirror;
    mMirror = 0;
    delete mCELTarget;
    mCELTarget = 0;
}

void CasSceneDefault::DoFirstUpdate()
{
    WeatherManager *weather = GetWeatherManager();
    weather->Resume(mTime);
    weather->SetForceRain(true);
    weather->SetToDefaultWeather();
}

void CasSceneDefault::SetMirrorProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane)
{
    if (mMirror)
        mMirror->SetProjectionParams(fieldOfView, nearPlane, farPlane);
}

void CasSceneDefault::PauseSequence()
{
    mPaused = 1;
}

void CasSceneDefault::UnpauseSequence()
{
    mPaused = 0;
}

void CasSceneDefault::Update(f32 dt)
{
    CasScene::Update(dt);
    if (mClosing && !mPaused)
        UpdateClosingSnapshot(dt);
}

int CasSceneDefault::GetMirrorCorners(EVec3 *corners) const
{
    void *to = corners;
    if (!to)
        return 0;
    const void *from = kMirrorClothingCorners;
    memcpy(to, from, sizeof(kMirrorClothingCorners));
    return 1;
}

// Who stands where on the boat: one row per snapshot, the first until the sequence starts.
u32 CasSceneDefault::MapSimIndexToCrewPosition(u32 index)
{
    int shot = mSnapShot;
    if (!IsClosingSequenceStarted())
        shot = 0;
    return kCASToCAFPositionMap[shot][index];
}

#ifdef NON_MATCHING
// The six Sims stand on bones of the boat's model. 13 of 39 words differ: the same
// instructions, but the first read of the bone is in $5 (the game: $3), which moves three
// copies by one register and swaps four pairs of neighbours. Tried: a local, an inline getter
// and a direct read for the bone, the early return, the && form, a local for the lot, and
// three shapes of GetNodeCount.
void CasSceneDefault::GetSimOrient(u32 index, EMat4 &orient)
{
    orient.Id();
    if (index < 6) {
        int bone = kSimBoatLocatorBones[index];
        if (bone < mMidLot->GetAnimController()->GetNodeCount())
            mMidLot->GetAnimController()->CalcNodeOrient(kSimBoatLocatorBones[index], orient);
    }
}
#endif

int CasSceneDefault::IsClosingSequenceStarted()
{
    return mClosing;
}

int CasSceneDefault::IsClosingSequenceComplete()
{
    if (mSnapShot == 5)
        return 1;
    if (mSnapShot == 4 && mFader.IsFadingIn())
        return 1;
    return 0;
}

f32 CasSceneDefault::GetSceneFade()
{
    if (mSnapShot == 5)
        return 1.0f;
    return mFader.GetFadeOpacity();
}

// Starts the fade three quarters of a second before the snapshot ends.
void CasSceneDefault::CheckStartFade()
{
    if (field_0xf4 >= kSnapShotIntervalDuration[mSnapShot] - 0.75f)
        mFader.FadeIn(0.75f);
}

// What the Sim at a place holds in the snapshot that is up, and the bone it hangs from.
int CasSceneDefault::GetPropBoneForSim(u32 index)
{
    u32 place = MapSimIndexToCrewPosition(index);
    switch (kCASSnapShotProps[mSnapShot][place]) {
    case 1:
    case 4:
    case 6:
    case 10:
        return 0x35;
    case 2:
    case 3:
    case 5:
    case 7:
    case 8:
    case 9:
        return 0x2d;
    case 0:
        return 0;
    }
    return 0;
}

EMidLotInstance *CasSceneDefault::GetPropForSim(u32 index)
{
    u32 place = MapSimIndexToCrewPosition(index);
    switch (kCASSnapShotProps[mSnapShot][place]) {
    case 1:
        return (EMidLotInstance *)field_0xc4;
    case 2:
        return (EMidLotInstance *)field_0xd0[0];
    case 3:
        return (EMidLotInstance *)field_0xd0[1];
    case 4:
        return (EMidLotInstance *)field_0xc8;
    case 5:
        return (EMidLotInstance *)field_0xd0[2];
    case 6:
        return (EMidLotInstance *)field_0xcc;
    case 7:
        return (EMidLotInstance *)field_0xe0;
    case 8:
        return (EMidLotInstance *)field_0xe4;
    case 9:
        return (EMidLotInstance *)field_0xe8;
    case 10:
        return (EMidLotInstance *)field_0xc0;
    case 0:
        return 0;
    }
    return 0;
}

void CasSceneDefault::DrawRoom(ERC *erc, const EMat4 &orient)
{
    CAS_SCENE_DRAW_ROOM(erc, orient)
}
