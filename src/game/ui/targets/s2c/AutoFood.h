#ifndef GAME_UI_TARGETS_S2C_AUTOFOOD_H
#define GAME_UI_TARGETS_S2C_AUTOFOOD_H

#include "game/ui/targets/s2c/INGTarget.h"

// Wii: AutoFood, which cooks for a Sim that acts on its own: a fridge like the ingredients
// screen's, used once by GenericSimCall 0x27. cXObjectPrims.cpp has a cut-down copy of it.
class AutoFood {
public:
    RefrigeratorManager mFridge; // 0x0
    // vptr                         0x1b48

    AutoFood() {}
    virtual ~AutoFood();
    int AutonomousFoodSelection(int meal, int object, int count); // 0x2A3A28
};

#endif
