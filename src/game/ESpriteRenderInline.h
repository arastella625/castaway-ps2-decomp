#ifndef GAME_ESPRITERENDERINLINE_H
#define GAME_ESPRITERENDERINLINE_H

#include "game/ESpriteRender.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/ERModel.h"
#include "game/ISimInstance.h"
#include "game/PlumbBob.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"

// What ESpriteRender's files share.

// Drops a reference and forgets it. The do { } while (0) is the original's: the label after it is
// aligned. Name ours.
#define RELEASE_REF(resource)      \
    do {                           \
        if (resource) {            \
            (resource)->DelRef();  \
            (resource) = 0;        \
        }                          \
    } while (0)

const u32 kSkillMeterModel = 0x4FFAFD38;

// Wii: ESim::SetPlumbBobState, inlined on PS2. It looks the marker up and doesn't use it.
inline void SetPlumbBobState(ESim *sim, u32 state)
{
    PlumbBob::Instance((PlumbBobOwner *)((u8 *)sim + 0x4f0));
    switch (state) {
    case 0:
        if (sim->mPlumbBobState == 1) {
            sim->mPlumbBobState = 5;
            sim->mPlumbBobTime = 0.0f;
        } else if (sim->mPlumbBobState != 0 && sim->mPlumbBobState != 5
                   && sim->mPlumbBobState != 7) {
            sim->mPlumbBobState = 7;
            sim->mPlumbBobTime = 0.0f;
        }
        break;
    case 1:
        if (sim->mPlumbBobState == 0) {
            sim->mPlumbBobState = 3;
            sim->mPlumbBobTime = 0.0f;
        } else if (sim->mPlumbBobState != 1 && sim->mPlumbBobState != 3
                   && sim->mPlumbBobState != 8) {
            sim->mPlumbBobState = 8;
            sim->mPlumbBobTime = 0.0f;
        }
        break;
    case 10:
        sim->mPlumbBobState = state;
        break;
    }
}

// Wii: EVec4's operator*(float).
inline EVec4 Scale(const EVec4 &v, f32 s)
{
    return EVec4(v.x * s, v.y * s, v.z * s, v.w * s);
}

#endif
