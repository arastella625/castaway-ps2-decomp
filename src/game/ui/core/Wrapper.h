#ifndef GAME_UI_CORE_WRAPPER_H
#define GAME_UI_CORE_WRAPPER_H

#include "game/statemachine/UIObjectBase.h"

// Wii: Wrapper, a UI movie with its panes. Only what the states call is declared.
class Wrapper : public UIObjectBase {
public:
    // Wii: WrapperShutdown; the logo and nunchuck states call it before deleting theirs.
    void WrapperShutdown(); // 0x19A590
};

#endif
