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
    u8 pad_0x0[0x40];
    eastl::vector<InteractorInfo, eastl::allocator> mInfos; // 0x40  one per player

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
