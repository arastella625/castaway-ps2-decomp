#ifndef GAME_INTERACTOR_INTERACTORMANAGER_H
#define GAME_INTERACTOR_INTERACTORMANAGER_H

#include "common/types.h"
#include "common/eastl.h"
#include "game/interactor/Interactor.h"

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
    struct PendingInteractor {
        int mType;
        const Interactor::InteractorParams *mParams;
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
    const InteractorInfo &GetPlayerInteractorInfo(int id) const;

    // Wii: GetVisualizer. The PS2 callers read the static without GetSingleton.
    static InteractorVisualizer *GetVisualizer() { return s_pVisualizer; }
    // The out-of-line copy (0x178020), which FloorPainter's OnCreate and OnDestroy call.
    static InteractorVisualizer *GetVisualizerOutOfLine();

    static InteractorManager *s_pInteractorManager; // 0x491FDC
    static InteractorVisualizer *s_pVisualizer;     // 0x491FE4
};

}

#endif
