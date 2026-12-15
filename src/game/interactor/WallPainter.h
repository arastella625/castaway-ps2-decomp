#ifndef GAME_INTERACTOR_WALLPAINTER_H
#define GAME_INTERACTOR_WALLPAINTER_H

#pragma interface

#include "game/interactor/RayManipulator.h"

namespace InteractorModule {

// Wii: WallPainter, the wallpaper tool; its constructor calls RayManipulator's. The PS2
// vtable is not placed yet, so only OnStop is declared.
class WallPainter : public RayManipulator {
public:
    virtual void OnStop(); // 0x16A430, the one that passes "WallPainter::OnStop"
    virtual void Draw(InteractorVisualizer &visualizer); // 0x17B6E0
};

}  // namespace InteractorModule

#endif
