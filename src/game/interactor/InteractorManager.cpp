#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/GrabManipulator.h"
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/RayInteractor.h"
#include "game/interactor/SimInteractor.h"
#include "game/interactor/WallManipulator.h"
#include "game/interactor/WallPainter.h"
#include "common/EGlobal.h"
#include "game/GameData.h"

int InteractorModule::SetCameraFilter(int player)
{
    return SetCameraFilterInline(player);
}

int InteractorModule::ClearCameraFilter(int player)
{
    return ClearCameraFilterInline(player);
}

InteractorModule::InteractorInputManager *InteractorModule::InteractorManager::GetInputManagerOutOfLine()
{
    return s_pInputManager;
}

InteractorModule::InteractorVisualizer *InteractorModule::InteractorManager::GetVisualizerOutOfLine()
{
    return s_pVisualizer;
}

// Wii: DestroyResources(FloorPainter &), out of line here, next to the manager's getters.
void InteractorModule::InteractorVisualizer::DestroyResources(FloorPainter &p)
{
    DestroyResourceSet(p);
}

// Wii: the DirectInteractor overloads keep no resources of their own.
int InteractorModule::InteractorVisualizer::CreateResources(DirectInteractor &d)
{
    return 1;
}

int InteractorModule::InteractorVisualizer::DestroyResources(DirectInteractor &d)
{
    return 1;
}

// The same body SimInteractor::PreDraw inlines: the player's draw entry gets the player and
// the cursor position, then goes into the house's draw table.
void InteractorModule::InteractorVisualizer::PreDraw(DirectInteractor &d)
{
    mOrderData[d.GetPlayerId()]->mPlayer = d.GetPlayerId();
    mOrderData[d.GetPlayerId()]->mPos = d.GetPos();
    _globals.mHouse->InsertHouseObject(mOrderData[d.GetPlayerId()]);
}

// Wii: each vector gets a named allocator, a temporary that takes 16 bytes of the frame.
InteractorModule::InteractorManager::InteractorManager()
    : field_0x0(0),
      mInteractors(eastl::allocator("InteractorManager")),
      mActive(eastl::allocator("InteractorManager")),
      mPending(eastl::allocator("InteractorManager")),
      field_0x3c(0),
      mInfos(eastl::allocator("InteractorManager"))
{
}

InteractorModule::InteractorManager *InteractorModule::InteractorManager::GetSingleton()
{
    if (!s_pInteractorManager)
        s_pInteractorManager = new InteractorManager;
    return s_pInteractorManager;
}

InteractorModule::Interactor *InteractorModule::InteractorManager::GetPlayerInteractor(int id, int type)
{
    if (IsValidPlayerId(id)) {
        ActiveInteractor &active = mActive[id];
        if (type == -1 || active.mType == type)
            return active.mInteractor;
    }
    return 0;
}

// An id that is not valid reads player 0's info.
const InteractorModule::InteractorInfo &InteractorModule::InteractorManager::GetPlayerInteractorInfo(int id) const
{
    if (!IsValidPlayerId(id))
        id = 0;
    return mInfos.mpBegin[id];
}

void InteractorModule::InteractorManager::Shutdown()
{
    if (field_0x0) {
        DestroyPlayerInteractorSets();
        s_pVisualizer->Shutdown();
        delete s_pVisualizer;
        s_pVisualizer = 0;
        delete s_pInputManager;
        s_pInputManager = 0;
        field_0x0 = 0;
    }
}

void InteractorModule::InteractorManager::Update(f32 seconds)
{
    if (field_0x0) {
        InteractorInputManager *input = s_pInputManager;
        for (int i = 0; i < input->mCount; i++)
            input->mInstances[i].Update(seconds);
        UpdateActivePlayerInteractors(seconds);
    }
}

int InteractorModule::InteractorManager::IsInitialized()
{
    return field_0x0;
}

// The type of the player's interactor, or -1.
int InteractorModule::InteractorManager::GetPlayerInteractorType(int id)
{
    if (!IsValidPlayerId(id))
        return -1;
    return mActive[id].mType;
}

// ChangeActiveInteractor with no interactor: type -1 and no params, at the next update.
bool InteractorModule::InteractorManager::ChangeActiveInteractorToNull(int id)
{
    if (!IsValidPlayerId(id))
        return false;
    u8 mask = 1 << id;
    if (field_0x3c & mask)
        return false;
    field_0x3c |= mask;
    mPending[id] = PendingInteractor(-1, 0);
    return true;
}

#ifdef NON_MATCHING
// Not measured: asm_filter.py refuses it. The range tests branch back to the first return, a
// short loop to the assembler, which is where the game has its extra nops.
// Nothing before Initialize, and no more than eight players.
int InteractorModule::InteractorManager::IsValidPlayerId(int id) const
{
    return IsValidPlayerIdInline(id);
}
#endif

// Makes the input sessions, the visualizer and each player's interactors; a second call
// replaces them. The first param is the player count, no larger than the second.
void InteractorModule::InteractorManager::Initialize(InteractorParams &params)
{
    mParams = params;
    if (mParams.field_0x0 < 0 || mParams.field_0x4 < 0 || mParams.field_0x0 > mParams.field_0x4)
        return;
    delete s_pInputManager;
    s_pInputManager = 0;
    s_pInputManager = new InteractorInputManager(mParams.field_0x0);
    delete s_pVisualizer;
    s_pVisualizer = 0;
    s_pVisualizer = new InteractorVisualizer;
    s_pVisualizer->Initialize();
    if (field_0x0)
        DestroyPlayerInteractorSets();
    CreatePlayerInteractorSets();
    mActive.clear();
    mActive.reserve(mParams.field_0x0);
    mActive.resize(mParams.field_0x0);
    field_0x3c = 0;
    mPending.clear();
    mPending.reserve(mParams.field_0x0);
    mPending.DoInsertValues(mPending.begin(), mParams.field_0x0, PendingInteractor(-1, 0));
    mInfos.clear();
    mInfos.reserve(mParams.field_0x0);
    mInfos.resize(mParams.field_0x0);
    field_0x0 = 1;
}

inline InteractorModule::DirectInteractor::DirectInteractor()
    : mControlStatus(0),
      mPerson(0),
      mReach(c_SelectionConeAngle),
      mPlumbBob(0),
      field_0x88(0),
      mAutonomous(0),
      mSimSwitcherOn(0),
      field_0x9c(0),
      field_0xa0(1.0f),
      field_0xa4(0),
      mMoved(false),
      mNumHighlighted(0),
      mMenuObjects(true),
      mAdvanceRightISim(0),
      mAdvanceLeftISim(0),
      mExpandedMenuISim(0),
      field_0xc8(0),
      mInObjectMenu(0)
{
    mInterestFade = 2;
    _gd.GetPlayerPiMenu()->InitDirectControlData();
}

// One interactor of each type per player, by the type's number. 8 is the social mode's, which
// is made elsewhere.
void InteractorModule::InteractorManager::CreatePlayerInteractorSets()
{
    mInteractors.reserve(mParams.field_0x0);
    // vector::resize, with the named allocator EASTL's default constructor makes: its temporary
    // takes 16 bytes of the frame.
    if (mParams.field_0x0 > mInteractors.size())
        mInteractors.DoInsertValues(mInteractors.end(), mParams.field_0x0 - mInteractors.size(),
                                    eastl::vector<Interactor *, eastl::allocator>(eastl::allocator("EASTL vector")));
    else
        mInteractors.erase(mInteractors.begin() + mParams.field_0x0, mInteractors.end());
    for (int i = 0; i < mParams.field_0x0; i++) {
        eastl::vector<Interactor *, eastl::allocator> &set = mInteractors[i];
        set.resize(10);
        set[0] = new DirectInteractor;
        set[0]->OnCreate();
        set[2] = new SimInteractor;
        set[2]->OnCreate();
        set[1] = new RayInteractor;
        set[1]->OnCreate();
        set[3] = new GrabManipulator;
        set[3]->OnCreate();
        set[7] = new PlaceManipulator;
        set[7]->OnCreate();
        set[4] = new WallManipulator;
        set[4]->OnCreate();
        set[5] = new WallPainter;
        set[5]->OnCreate();
        set[6] = new FloorPainter;
        set[6]->OnCreate();
        set[8] = 0;
        set[9] = new HutPlaceManipulator;
        set[9]->OnCreate();
    }
}

// BUG: the last interactor, the hut placer at 9, is never destroyed (the Wii's too).
void InteractorModule::InteractorManager::DestroyPlayerInteractorSets()
{
    for (int i = 0; i < mParams.field_0x0; i++) {
        Interactor *active = GetPlayerInteractorInline(i, -1);
        if (active)
            active->OnStop();
        eastl::vector<Interactor *, eastl::allocator> &set = mInteractors[i];
        if (set[0]) {
            set[0]->OnDestroy();
            delete set[0];
            set[0] = 0;
        }
        if (set[2]) {
            set[2]->OnDestroy();
            delete set[2];
            set[2] = 0;
        }
        if (set[1]) {
            set[1]->OnDestroy();
            delete set[1];
            set[1] = 0;
        }
        if (set[3]) {
            set[3]->OnDestroy();
            delete set[3];
            set[3] = 0;
        }
        if (set[7]) {
            set[7]->OnDestroy();
            delete set[7];
            set[7] = 0;
        }
        if (set[4]) {
            set[4]->OnDestroy();
            delete set[4];
            set[4] = 0;
        }
        if (set[5]) {
            set[5]->OnDestroy();
            delete set[5];
            set[5] = 0;
        }
        if (set[6]) {
            set[6]->OnDestroy();
            delete set[6];
            set[6] = 0;
        }
        if (set[8]) {
            set[8]->OnDestroy();
            delete set[8];
            set[8] = 0;
        }
    }
}

// Makes each waiting change of interactor, then runs the active ones: update, highlights, the
// player's info, and the camera's limit on where the cursor can be.
void InteractorModule::InteractorManager::UpdateActivePlayerInteractors(f32 seconds)
{
    for (int i = 0; i < mParams.field_0x0; i++) {
        u8 mask = 1 << i;
        ActiveInteractor &active = mActive[i];
        if (field_0x3c & mask) {
            field_0x3c &= ~mask;
            int type = mPending[i].mType;
            if (active.mType != -1 && active.mType != type && active.mInteractor) {
                active.mInteractor->OnStop();
                active.mInteractor = 0;
            }
            if (type != -1 && active.mType != type) {
                Interactor *next = mInteractors[i][type];
                if (next) {
                    active.mType = type;
                    active.mInteractor = next;
                    const Interactor::InteractorParams *params = mPending[i].mParams;
                    active.mInteractor->OnStart(params);
                    delete params;
                    mPending[i].mParams = 0;
                }
            } else if (type != -1 && active.mType == type) {
                delete mPending[i].mParams;
                mPending[i].mParams = 0;
            } else if (type == -1) {
                active.mType = -1;
                active.mInteractor = 0;
            }
        }
        if (active.mType != -1 && active.mInteractor) {
            ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
            active.mInteractor->AttachCamera(camera);
            active.mInteractor->Update(seconds);
            if (_globals.mHouse && _globals.mHouse->mObjects)
                active.mInteractor->UpdateObjectHighlights(_globals.mHouse->mObjects);
            active.mInteractor->GetInteractorInfo(mInfos[i]);
            if (camera)
                camera->ValidateCursorPosition(active.mInteractor->GetPos());
            active.mInteractor->AttachCamera(0);
        }
    }
}

void InteractorModule::ShutdownInteractorModule()
{
    CameraManager::GetSingleton()->SetCamera(0);
    CameraManager::GetSingleton()->SetCamera(0);
    InteractorManager::GetSingletonInline()->Shutdown();
}

// Sets up for one player and queues the first interactor: type 1 (the ray) when the global at
// 0x170 is 1, else type 0 (direct control). The part for a second player never runs.
void InteractorModule::InitializeInteractorModule()
{
    InteractorManager::InteractorParams params;
    params.field_0x0 = 1;
    params.field_0x4 = 2;
    InteractorManager::GetSingletonInline()->Initialize(params);
    Interactor::InteractorParams start;
    if (_globals.field_0x170[0] == 1)
        start.field_0x0 = 1;
    else
        start.field_0x0 = 0;
    start.mPlayer = 0;
    start.mCallback = 0;
    start.mUserData = 0;
    InteractorManager::GetSingletonInline()->ChangeActiveInteractorInline(&start);
    if (params.field_0x0 == 2) {
        if (_globals.field_0x170[1] == 1)
            start.field_0x0 = 2;
        else
            start.field_0x0 = 0;
        start.mPlayer = 1;
        InteractorManager::GetSingletonInline()->ChangeActiveInteractorInline(&start);
    }
}
