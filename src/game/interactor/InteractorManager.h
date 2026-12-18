#ifndef GAME_INTERACTOR_INTERACTORMANAGER_H
#define GAME_INTERACTOR_INTERACTORMANAGER_H

#include "common/types.h"
#include "common/eastl.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"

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
    };
    // Wii: eastl::pair<InteractorType, const InteractorParams *>, made from a pair of T.
    struct PendingInteractor {
        int mType;
        const Interactor::InteractorParams *mParams;
        PendingInteractor() {}
        template <class Params> PendingInteractor(const eastl::pair<int, Params *> &other)
            : mType(other.first), mParams(other.second) {}
    };

    int field_0x0;                 // 0x00  Wii byte
    InteractorParams mParams;      // 0x04
    eastl::vector<eastl::vector<Interactor *, eastl::allocator>, eastl::allocator> mInteractors; // 0x0c
    eastl::vector<ActiveInteractor, eastl::allocator> mActive;   // 0x1c  one per player
    eastl::vector<PendingInteractor, eastl::allocator> mPending; // 0x2c  Wii pair<InteractorType, const InteractorParams *>
    u8 field_0x3c;                 // 0x3c
    eastl::vector<InteractorInfo, eastl::allocator> mInfos; // 0x40  one per player

    InteractorManager();
    static InteractorManager *GetSingleton();
    // Wii: GetPlayerInteractor(int, InteractorType); the callers' int type is in the PS2 name.
    // A type of -1 takes any interactor.
    Interactor *GetPlayerInteractor(int id, int type);

    int IsValidPlayerId(int id) const; // 0x178038
    // Wii's names.
    int GetPlayerInteractorType(int id);       // 0x177EC8
    bool ChangeActiveInteractorToNull(int id); // 0x177E38, false while a change waits
    // Wii: ChangeActiveInteractor<T>(const T *, bool), inlined on PS2. The interactor of the
    // params' type takes over at the next update; a player has one change waiting at a time.
    template <class Params> bool ChangeActiveInteractor(const Params *params);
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

// Wii: ClearCameraFilter(int), a free function in the namespace: clears the camera's
// controller filter when the player has an input session; 1 if it did. FloorPainter::OnStop
// calls the out-of-line copy (0x178640), ObjectManipulator::OnStop inlines it.
int ClearCameraFilter(int player);

void ShutdownInteractorModule(); // 0x178088

// Wii: ClampPosToWorld(EVec3 &), a free function in the namespace. Return type not known.
void ClampPosToWorld(EVec3 &pos); // 0x152EA8

}

#endif
