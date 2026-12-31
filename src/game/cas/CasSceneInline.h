#ifndef GAME_CAS_CASSCENEINLINE_H
#define GAME_CAS_CASSCENEINLINE_H

#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EMirrorPortal.h"
#include "engine/graphics/ERC.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/cas/CasMediatorInline.h"
#include "game/cas/CasScene.h"
#include "game/cas/ReleaseMacros.h"
#include "game/interactor/CameraManager.h"
#include "game/level/EResource.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "weather/WeatherManager.h"

// Wii: EMat4's operator*=. It returns the matrix by value, so the caller has a spare copy.
inline EMat4 MultiplyBy(EMat4 &mat, const EMat4 &by)
{
    EMat4 product;
    product.Mult4x4(mat, by);
    CopyMat4(&mat, product);
    return mat;
}

// Wii: Effects::Vec3CrossProduct, inlined on PS2.
static inline void Vec3CrossProduct(const EVec3 &a, const EVec3 &b, EVec3 &out)
{
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

// The scenes' destructors contain CasScene's and CasListener's.
inline CasListener::~CasListener()
{
}

#ifndef CASSCENE_DESTRUCTOR_OUT_OF_LINE // CasScene.cpp has the copy at 0x143738
inline
// The room, the mirror's picture of it with the Sim, and the room's own model, which only shows
// while the mirror is up. CasSceneDefault::DrawRoom and CasSceneInGame::DrawRoom are the same.
#define CAS_SCENE_DRAW_ROOM(erc, orient)                                                       \
    bool mirror = mMediator && mMediator->GetNavTarget()                                       \
        && mMediator->GetNavTarget()->IsViewingMirror() && mMirror;                            \
    if (mirror) {                                                                              \
        mMirror->StartRendering(*mWindow, erc);                                                \
        EMat4 identity;                                                                        \
        identity.Id();                                                                         \
        erc->ModelMatrices(&identity, 1);                                                      \
        if (mLevel)                                                                            \
            mLevel->Draw(erc);                                                                 \
        mMediator->DrawSim(erc);                                                               \
        mMirror->StopRendering(*mWindow, erc);                                                 \
    }                                                                                          \
    if (mLevel) {                                                                              \
        EMat4 identity;                                                                        \
        identity.Id();                                                                         \
        erc->ModelMatrices(&identity, 1);                                                      \
        mLevel->Draw(erc);                                                                     \
    }                                                                                          \
    if (field_0xb0 && mirror) {                                                                \
        EMat4 mat(*((ERModel *)field_0xb0)->GetScaleMatrix());                                 \
        MultiplyBy(mat, orient);                                                               \
        erc->ModelMatrices(&mat, 1);                                                           \
        EVec3 position(mat.m[3][0], mat.m[3][1], mat.m[3][2]);                                 \
        ApplyLighting(erc, position, false);                                                   \
        ((ERModel *)field_0xb0)->Draw(erc);                                                    \
    }

#endif
CasScene::~CasScene()
{
    RELEASE_RESOURCE(mLevel);
    delete mWindow;
    mWindow = 0;
    if (mAmbientScore) {
        mAmbientScore->Stop();
        delete mAmbientScore;
        mAmbientScore = 0;
    }
    GetWeatherManager()->Suspend();
}

#endif
