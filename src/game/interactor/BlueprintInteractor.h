#ifndef GAME_INTERACTOR_BLUEPRINTINTERACTOR_H
#define GAME_INTERACTOR_BLUEPRINTINTERACTOR_H

#pragma interface

#include "common/types.h"
#include "game/interactor/Interactor.h"

namespace InteractorModule {

// Wii: BlueprintInteractor, between Interactor and RayManipulator: RayManipulator's Wii
// constructor calls its constructor, which calls Interactor's and clears its one field. Its
// Wii vtable overrides only the destructor. The build tools' commands read the static mode
// flag (FloorPainter::OnCommandRepeated, where the Wii reads m_blueprintMode).
class BlueprintInteractor : public Interactor {
public:
    int mBlueprintVisRef;  // 0x6c  Wii +0x6C; SetBlueprintModeInteractorChanging adds the cursor ref

    // Wii's names. 0x17B868 passes the label "BlueprintInteractor::ExitBlueprintMode" on both
    // builds, but the Wii calls it SetBlueprintModeInteractorChanging at the same places
    // (ObjectManipulator::OnStop, FloorPainter::OnStop).
    void SetBlueprintModeInteractorChanging(); // 0x17B868
    void ExitBlueprintMode();                  // 0x16D6F8

    static int m_blueprintMode; // 0x49208C  Wii byte
};

}

#endif
