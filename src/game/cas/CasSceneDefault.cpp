#include "game/cas/CasSceneDefault.h"
#include "game/cas/CasSceneInline.h"
#include "engine/manager/EDatasetManager.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/eastl.h"
#include "engine/core/EEngine.h"
#include "engine/manager/EModelManager.h"
#include "game/cas/CasSimRenderer.h"
#include "game/level/ELevelManager.h"
#include "game/level/ERLevel.h"
#include "game/level/LightingEntry.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/NghResFile.h"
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
    UIAUDIO::Instance()->PlaySound(kSnapShotSamples[0]);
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

// The six Sims stand on bones of the boat's model. 13 of 39 words differ: the same
void CasSceneDefault::GetSimOrient(u32 index, EMat4 &orient)
{
    orient.Id();
    if (index < 6) {
        int bone = kSimBoatLocatorBones[index];
        if (bone < mMidLot->GetAnimController()->GetNodeCount())
            mMidLot->GetAnimController()->CalcNodeOrient(kSimBoatLocatorBones[index], orient);
    }
}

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
        return field_0xc4;
    case 2:
        return field_0xd0[0];
    case 3:
        return field_0xd0[1];
    case 4:
        return field_0xc8;
    case 5:
        return field_0xd0[2];
    case 6:
        return field_0xcc;
    case 7:
        return field_0xe0;
    case 8:
        return field_0xe4;
    case 9:
        return field_0xe8;
    case 10:
        return field_0xc0;
    case 0:
        return 0;
    }
    return 0;
}

void CasSceneDefault::DrawRoom(ERC *erc, const EMat4 &orient)
{
    CAS_SCENE_DRAW_ROOM(erc, orient)
}

// Wii: Effects::Vec3CrossProduct, inlined on PS2.
static inline void Vec3CrossProduct(const EVec3 &a, const EVec3 &b, EVec3 &out)
{
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

// Finds one of the props the closing sequence uses and hides it.
#define FIND_HIDDEN(field, type) \
    if (!field) { \
        field = mLevel->FindMidLotInstance(type); \
        if (field) \
            field->mHidden = true; \
    }

// Loads the boat again: its level with the time and the light of a new game, the props and the mirror.
void CasSceneDefault::Reload()
{
    mFieldOfView = 45.0f;
    mNearPlane = 0.1f;
    mFarPlane = 50.0f;
    mAdvanceTime = false;
    mTime.SetTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
        GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);
    RELEASE_RESOURCE(mLevel);
    RELEASE_RESOURCE(field_0xb0);
    delete mMirror;
    mMirror = 0;
    EResource *dataset = 0;
    if (_datasetman.IsValid(GetRoomModelId()))
        dataset = _datasetman.EResourceManager::AddRef(GetRoomModelId(), 0, 0);
    u32 id = GetRoomModelId();
    mLevel = (ERLevel *)_levelman.AddRef(id, 0, 0);
    if (mLevel) {
        _pEngine->mCurrentLevel = mLevel;
        mLevel->SetDayNightLightTable(_globals.GetDefaultLightingSequence());
        mLevel->SetSunYawOffset(0.0f);
        mLevel->SetRoomCount(1);
        Level::CreatedLightingEntry entry;
        mLevel->OutsideLightsInit(9.0f, entry);
        mLevel->ResetLightLocations();
        mLevel->InitializeLightingGrid();
        if (!mLevel->MidLotInitDone())
            mLevel->CreateMidLotObjects();
        if (!mMidLot)
            mMidLot = mLevel->FindMidLotInstance(4);
        if (!field_0xbc)
            field_0xbc = mLevel->FindMidLotInstance(5);
        FIND_HIDDEN(field_0xc0, 0x12)
        FIND_HIDDEN(field_0xe0, 6)
        FIND_HIDDEN(field_0xe4, 7)
        FIND_HIDDEN(field_0xe8, 8)
        FIND_HIDDEN(field_0xc4, 0xe)
        FIND_HIDDEN(field_0xc8, 0xf)
        FIND_HIDDEN(field_0xcc, 0x10)
        if (!field_0xdc) {
            eastl::vector<EMidLotInstance *, eastl::allocator> instances = eastl::vector<EMidLotInstance *, eastl::allocator>(eastl::allocator());
            mLevel->GetAllMidLotInstances(0x11, instances);
            u32 count = 0;
            for (EMidLotInstance **it = instances.begin(); it != instances.end(); ++it) {
                if (count < 3) {
                    field_0xd0[count] = *it;
                    if (field_0xd0[count])
                        field_0xd0[count]->mHidden = true;
                    count++;
                }
            }
            field_0xdc = true;
        }
    }
    field_0xb0 = _modelman.AddRef(0xCA9378D8, 0, 0);
    EVec3 corners[4];
    EVec3 moved[4];
    if (GetMirrorCorners(corners)) {
        mMirror = new EMirrorPortal;
        mMirror->SetNumCorners(4);
        mMirror->SetMirrorShader(0xAB5FDCCC);
        SetMirrorProjectionParams(45.0f, 0.0f, 5.0f);
        EVec3 a = corners[1] - corners[0];
        EVec3 b = corners[2] - corners[0];
        EVec3 normal;
        Vec3CrossProduct(a, b, normal);
        Normalize(normal);
        for (int i = 0; i < 4; i++) {
            moved[i] = corners[i] + normal * 0.006f;
            mMirror->SetCorner(i, moved[i]);
        }
    }
    if (dataset)
        _datasetman.DelRef(dataset, 0);
}

void CasSceneDefault::UpdateClosingSnapshot(f32 dt)
{
    field_0xf4 += dt;
    if (mOwnsCELTarget && SwitchCellPhone(kSnapShotPhoneStates[4]))
        mOwnsCELTarget = 0;
    if (field_0xf4 >= kSnapShotIntervalDuration[mSnapShot])
        AdvanceClosingSnapshot();
    if (!mFader.IsFadingIn())
        CheckStartFade();
    mFader.FadeUpdate(dt);
    if (mFader.IsFadedIn() && mSnapShot != 5)
        mFader.FadeOut(0.0f); // BUG: divides by zero (Wii too)
    CAFTarget *caf = mMediator->GetCAFTarget();
    if (caf)
        caf->UpdateSimAnimations();
}

// CasSimRenderer::SetProp, which AdvanceClosingSnapshot contains.
static inline void SetPropInline(CasSimRenderer *renderer, EMidLotInstance *prop, u32 bone)
{
    if (renderer->mProp)
        renderer->mProp->mHidden = 1;
    renderer->mProp = prop;
    renderer->mPropBone = bone;
    if (prop)
        prop->mHidden = 0;
}

void CasSceneDefault::AdvanceClosingSnapshot()
{
    bool changed = false;
    switch (mSnapShot) {
    case 0:
        mSnapShot = 1;
        SwitchCellPhone(kSnapShotPhoneStates[1]);
        UIAUDIO::Instance()->PlaySound(kSnapShotSamples[1]);
        changed = true;
        break;
    case 1:
        mSnapShot = 3;
        SwitchCellPhone(kSnapShotPhoneStates[3]);
        GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[3], 1, true);
        UIAUDIO::Instance()->PlaySound(kSnapShotSamples[3]);
        changed = true;
        break;
    case 2:
        mSnapShot = 4;
        SwitchCellPhone(kSnapShotPhoneStates[4]);
        GetWeatherManager()->SetForceRain(true);
        GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[2], 1, true);
        UIAUDIO::Instance()->PlaySound(kSnapShotSamples[4]);
        changed = true;
        break;
    case 3:
        mSnapShot = 2;
        SwitchCellPhone(kSnapShotPhoneStates[2]);
        GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[1], 2, true);
        UIAUDIO::Instance()->PlaySound(kSnapShotSamples[2]);
        changed = true;
        break;
    case 4:
        mSnapShot = 5;
        GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[0], 0, true);
        GetWeatherManager()->ClearWeatherEvents();
        GetWeatherManager()->SetForceRain(false);
        changed = true;
        break;
    }
    if (changed) {
        field_0xf4 = 0.0f;
        if (mMidLot) {
            mMidLot->GetAnimController()->SetTrackAnim((eTrackFlags)1, kSnapShotBoatAnimations[mSnapShot], 0, -1.0f, 0);
            mMidLot->GetAnimController()->Update(0, 0, EVec3(1.0f));
        }
        CAFTarget *caf = mMediator->GetCAFTarget();
        if (caf)
            caf->UpdateSimAnimationTracksForNewSlide(mSnapShot);
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            CAFTarget *target = mMediator->GetCAFTarget();
            if (target && target->HasCharacterInSlot(i)) {
                CasSimRenderer *renderer = target->mRenderers[i % NghResFile::GetNumSimsPerFamily()];
                if (renderer) {
                    EMidLotInstance *prop = GetPropForSim(i);
                    SetPropInline(renderer, prop, GetPropBoneForSim(i));
                }
            }
        }
    }
}
