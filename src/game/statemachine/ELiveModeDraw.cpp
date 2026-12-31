#include "game/statemachine/ELiveMode.h"
#include "common/EGlobal.h"
#include "engine/effects/FrameEffectsManager.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/EPictureInPicture.h"
#include "game/ESpriteRender.h"
#include "game/GameData.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"

// Wii's name. The player number isn't used.
static inline void RenderPostProcessEffects(int player, ERC *erc)
{
    FrameEffectsManager *effects = _globals.mCameraDirector->GetFrameEffectsManager();
    if (!effects)
        return;
    FrameEffect *bloom = effects->BloomObject();
    FrameEffect *blur = effects->MotionBlurObject();
    if (bloom)
        bloom->Update(_dt, erc);
    if (blur)
        blur->Update(_dt, erc);
}

// Wii's name. The lot through the player's camera, then the camera's window once more for what is
// drawn after.
void ELiveMode::DrawMain(ERC *erc)
{
    ESimsCam *cam = 0;
    if (!field_0x20)
        cam = _gd.GetPlayerCamera();
    if (cam) {
        _globals.SetCameraDirector(_globals.mCameraDirector);
        _globals.SetCam(cam);
        E3DWindow *window = cam->GetWin();
        window->SetProjection(cam->GetFov() * _pGfx->GetActualScreenYSize() / _pGfx->GetActualScreenXSize(),
                              _pGfx->GetScreenAspect(), cam->GetNearPlane(), cam->GetFarPlane());
        window->SetFrustumType(1);
        window->SetViewport(TRect<f32>(0, 0, 1, 1));
        window->Select(erc);
        _globals.field_0x17c = 0;
        erc->ModelMatrixId();
        if (_globals.mHouse) {
            InteractorModule::InteractorManager::GetVisualizerOutOfLine()->SetupDrawCallback(_globals.mHouse, 0);
            _globals.mSpriteRenderMan->DrawIntoOrderTable();
            _globals.mHouse->Draw(erc);
            if (_globals.mPictureInPicture)
                _globals.mPictureInPicture->Draw(erc);
        }
        erc->ModelMatrixId();
        if (!_globals.mHouse)
            _globals.mSpriteRenderMan->DrawDirectly(erc);
        _globals.field_0x190->Draw(erc);
        _globals.mCam->DrawCameraInfo(erc);
        RenderPostProcessEffects(0, erc);
    }
    if (_globals.mCam)
        _globals.mCam->GetWin()->Select(erc);
}
