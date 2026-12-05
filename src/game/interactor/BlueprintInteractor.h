#ifndef GAME_INTERACTOR_BLUEPRINTINTERACTOR_H
#define GAME_INTERACTOR_BLUEPRINTINTERACTOR_H

#include "common/types.h"

namespace InteractorModule {

// Wii: BlueprintInteractor. Only its static mode flag is declared: the build tools' commands
// read it (FloorPainter::OnCommandRepeated, where the Wii reads m_blueprintMode).
class BlueprintInteractor {
public:
    static int m_blueprintMode; // 0x49208C  Wii byte
};

}

#endif
