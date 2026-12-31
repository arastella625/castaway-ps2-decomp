#ifndef GAME_INTERACTOR_INTERACTORMANAGER_H
#define GAME_INTERACTOR_INTERACTORMANAGER_H

#include "common/types.h"
#include "common/eastl.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"

class CTilePt;
class FTilePt;
class cXPerson;

namespace InteractorModule {

class InteractorVisualizer;

// Wii: InteractorManager, which owns each player's interactors. One instance, made on demand
// by GetSingleton (0x177FC8).
class InteractorManager {
public:
    // Wii: InteractorManager::InteractorParams, two words the constructor sets to -1.
    class InteractorParams {
    public:
        int field_0x0;
        int field_0x4;
        InteractorParams() : field_0x0(-1), field_0x4(-1) {}
    };
    // Wii: ActiveInteractor, each player's current interactor and its type.
    struct ActiveInteractor {
        int mType;                 // 0x0
        Interactor *mInteractor;   // 0x4
        ActiveInteractor() : mType(-1), mInteractor(0) {}
    };
    // Wii: eastl::pair<InteractorType, const InteractorParams *>, made from a pair of T.
    struct PendingInteractor {
        int mType;
        const Interactor::InteractorParams *mParams;
        PendingInteractor() {}
        // Wii: make_pair(type, params) (ChangeActiveInteractorToNull).
        PendingInteractor(int type, const Interactor::InteractorParams *params)
            : mType(type), mParams(params) {}
        template <class Params> PendingInteractor(const eastl::pair<int, Params *> &other)
            : mType(other.first), mParams(other.second) {}
    };

    int field_0x0;                 // 0x00  Wii byte; IsInitialized returns it
    // IsValidPlayerId compares the id with the first word (Wii too): the player count.
    InteractorParams mParams;      // 0x04
    eastl::vector<eastl::vector<Interactor *, eastl::allocator>, eastl::allocator> mInteractors; // 0x0c
    eastl::vector<ActiveInteractor, eastl::allocator> mActive;   // 0x1c  one per player
    eastl::vector<PendingInteractor, eastl::allocator> mPending; // 0x2c  Wii pair<InteractorType, const InteractorParams *>
    u8 field_0x3c;                 // 0x3c
    eastl::vector<InteractorInfo, eastl::allocator> mInfos; // 0x40  one per player

    InteractorManager();
    static InteractorManager *GetSingleton();
    // The two with their bodies, for the callers that contain them (DestroyObject).
    static InteractorManager *GetSingletonInline()
    {
        if (!s_pInteractorManager)
            s_pInteractorManager = new InteractorManager;
        return s_pInteractorManager;
    }
    Interactor *GetPlayerInteractorInline(int id, int type)
    {
        if (IsValidPlayerId(id)) {
            ActiveInteractor &active = mActive[id];
            if (type == -1 || active.mType == type)
                return active.mInteractor;
        }
        return 0;
    }
    // Wii: GetPlayerInteractor(int, InteractorType); the callers' int type is in the PS2 name.
    // A type of -1 takes any interactor.
    Interactor *GetPlayerInteractor(int id, int type);

    int IsValidPlayerId(int id) const; // 0x178038
    // Its body, which InitializeInteractorModule contains.
    int IsValidPlayerIdInline(int id) const
    {
        if (!field_0x0)
            return 0;
        if (id < 0 || id >= mParams.field_0x0 || id >= 8)
            return 0;
        return 1;
    }
    // Wii's names, all four.
    void Initialize(InteractorParams &params); // 0x14FDD0
    void CreatePlayerInteractorSets();     // 0x150310
    void Shutdown();                       // 0x1501F0
    void Update(f32 seconds);              // 0x177DA8
    void DestroyPlayerInteractorSets();    // 0x1507B8
    void UpdateActivePlayerInteractors(f32 seconds); // 0x150B28
    // Wii's names.
    int GetPlayerInteractorType(int id);       // 0x177EC8
    bool ChangeActiveInteractorToNull(int id); // 0x177E38, false while a change waits
    // Wii: ChangeActiveInteractor<T>(const T *, bool), inlined on PS2. The interactor of the
    // params' type takes over at the next update; a player has one change waiting at a time.
    template <class Params> bool ChangeActiveInteractor(const Params *params);
    // The same with IsValidPlayerId inlined (InitializeInteractorModule).
    template <class Params> bool ChangeActiveInteractorInline(const Params *params);
    // Wii: IsInitialized, a getter of field_0x0. Declared for ActionMenu::CloseMenu.
    int IsInitialized(); // 0x178030
    const InteractorInfo &GetPlayerInteractorInfo(int id) const;

    // Wii: GetVisualizer. The PS2 callers read the static without GetSingleton.
    static InteractorVisualizer *GetVisualizer() { return s_pVisualizer; }
    // The out-of-line copy (0x178020), which FloorPainter's OnCreate and OnDestroy call.
    static InteractorVisualizer *GetVisualizerOutOfLine();
    // Wii: GetInputManager. Inlined in SocialModeInteractor::OnStop; FloorPainter::OnStop calls
    // the out-of-line copy (0x178010).
    static InteractorInputManager *GetInputManager() { return s_pInputManager; }
    static InteractorInputManager *GetInputManagerOutOfLine();

    static InteractorManager *s_pInteractorManager; // 0x491FDC
    static InteractorInputManager *s_pInputManager; // 0x491FE0
    static InteractorVisualizer *s_pVisualizer;     // 0x491FE4
};

template <class Params>
inline bool InteractorManager::ChangeActiveInteractor(const Params *params)
{
    int id = params->mPlayer;
    if (!IsValidPlayerId(id))
        return false;
    u8 mask = 1 << id;
    if (field_0x3c & mask)
        return false;
    field_0x3c |= mask;
    Params *copy = new Params;
    *copy = *params;
    mPending[id] = eastl::pair<int, Params *>(copy->field_0x0, copy);
    return true;
}

template <class Params>
inline bool InteractorManager::ChangeActiveInteractorInline(const Params *params)
{
    int id = params->mPlayer;
    if (!IsValidPlayerIdInline(id))
        return false;
    u8 mask = 1 << id;
    if (field_0x3c & mask)
        return false;
    field_0x3c |= mask;
    Params *copy = new Params;
    *copy = *params;
    mPending[id] = eastl::pair<int, Params *>(copy->field_0x0, copy);
    return true;
}

inline int ClearCameraFilterInline(int player)
{
    if (!InteractorManager::GetInputManager()->GetSessionData(player))
        return 0;
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera) {
        camera->ClearControllerFilterId();
        return 1;
    }
    return 0;
}

// Wii: SetCameraFilter, inlined in WallManipulator::OnStart: gives the camera the player's
// session filter.
inline int SetCameraFilterInline(int player)
{
    InteractorInputManager::InstanceData *data = InteractorManager::GetInputManager()->GetSessionData(player);
    if (!data)
        return 0;
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera) {
        camera->SetControllerFilterId(data->mFilter);
        return 1;
    }
    return 0;
}

// Wii: ClearCameraFilter(int), a free function in the namespace: clears the camera's
// controller filter when the player has an input session; 1 if it did. FloorPainter::OnStop
// calls the out-of-line copy (0x178640), ObjectManipulator::OnStop inlines it.
int ClearCameraFilter(int player);
// Wii: the opposite: gives the camera the session's filter.
int SetCameraFilter(int player); // 0x1785D0

void ShutdownInteractorModule(); // 0x178088
void InitializeInteractorModule(); // 0x1520D0  Wii's name

// Wii: ClampPosToWorld(EVec3 &), a free function in the namespace. Return type not known.
void ClampPosToWorld(EVec3 &pos); // 0x152EA8
// The same: the tools' helpers, Wii's names.
enum IMSnapType {
    kSnapNone = 0,
    kSnapCenter = 1,
    kSnapCorner = 2,
    kSnapCenterY = 3,
    kSnapCenterX = 4
};
// Wii: which side of a wall line the camera sees; the point it can return is optional.
int GetVisibleSideOfWall(ESimsCam *camera, const EVec3 &from, const EVec3 &to, EVec3 *point); // 0x153DF0
extern EVec3 white; // 0x50ABD0  Wii's name
extern EVec3 green; // 0x50ABE0  Wii's name
extern EVec3 red;   // 0x50ABF0  Wii's name
extern f32 kCursorBaseAdditionalRotation; // 0x50AC44  Wii's name
void SnapPositionToTile(const EVec3 &pos, EVec3 &snapped, IMSnapType type); // 0x152390
f32 GetCameraRelativeStickAngle(EVec2 &stick, ESimsCam *camera, f32 *stickAngle); // 0x1524E8
void MoveCursorAlongCameraTargetVector(EVec3 &pos, EVec2 &axis, ESimsCam *camera, f32 speed); // 0x152700
void MoveCursorOneTileAlongCameraTargetVector(EVec3 &pos, EVec2 &axis, ESimsCam *camera, IMSnapType type); // 0x152A80
int IsPosOutsideWorld(const EVec3 &pos);                  // 0x178268
bool IsCameraDirectorInControl();                         // 0x178598
cXObject *CreateObjectFromGUID(u32 guid);                 // 0x178338
void UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(cXObject *object); // 0x1783C0
u16 GetRoomIdFromPoint(const class CTilePt &tile);        // 0x1542A8
void ConvertVertsToTiles(const EVec3 &from, const EVec3 &to, class CTilePt &fromTile, class CTilePt &toTile); // 0x154078
void ForcePointDir(class CTilePt &from, class CTilePt &to); // 0x154378
void GetObjectInstancesList(cXObject *object, TNodeList<ISimInstance *> &instances); // 0x153A28
void GetPersonPosition(EVec3 *pos, const class cXPerson *person, bool ground, bool highest); // 0x1780F8
int DestroyObject(cXObject *object);                      // 0x152FA0
int CanObjectBeDestroyed(cXObject *object);               // 0x153070
int SetDirection(int direction, cXObject *object);        // 0x1538E8
int FinalUserPlaceObject(cXObject *object, struct PlacementData *data); // 0x153680
void ShadeModelToShowValidState(cXObject *object, bool valid); // 0x153B50
int IsLegalToPlaceMultiTileAtLocation(cXObject *object, class FTilePt &tile); // 0x153160, name ours
int IsLegalToPlaceSingleTileAtLocation(cXObject *object, class FTilePt &tile, struct PlacementData &data); // 0x153260

}

#endif
