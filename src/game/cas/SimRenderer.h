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
// and SimRendererNoShader.cpp (in game) need is declared.
class SimRenderer {
public:
    static void Render(ERC *erc, SimModelTSC6 *model, const EAnimController &controller, EShader *shader,
                       const EMat4 *matrices, u32 count, bool a, bool b, bool c); // 0x34EE78
    static void Render(ERC *erc, SimModelTSC6 *model, const EIStaticModel **models,
                       const EAnimController &controller, EShader *shader, const EMat4 *matrices,
                       u32 count);                                                // 0x34EFB0
    // Wii's names. MorphParts rebuilds the models that change shape; with `all`, those the morph
    // targets reach as well.
    static void MorphParts(SimModelTSC6 *model, bool all);                        // 0x33C050
    static void RenderNoShader(ERC *erc, SimModelTSC6 *model, const EAnimController &controller,
                               EShader *shader, EMat4 *matrices, u32 count, bool all); // 0x34F118
};

#endif
