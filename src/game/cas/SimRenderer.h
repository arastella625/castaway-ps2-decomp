#ifndef GAME_CAS_SIMRENDERER_H
#define GAME_CAS_SIMRENDERER_H

#include "common/types.h"

class EAnimController;
class EIStaticModel;
class ERC;
class EShader;
class SimModelTSC6;
struct EMat4;

// Wii: SimRenderer, which draws a Sim's models posed by a controller. Only what SimImageMaker
// calls is declared.
class SimRenderer {
public:
    static void Render(ERC *erc, SimModelTSC6 *model, const EAnimController &controller, EShader *shader,
                       const EMat4 *matrices, u32 count, bool a, bool b, bool c); // 0x34EE78
    static void Render(ERC *erc, SimModelTSC6 *model, const EIStaticModel **models,
                       const EAnimController &controller, EShader *shader, const EMat4 *matrices,
                       u32 count);                                                // 0x34EFB0
};

#endif
