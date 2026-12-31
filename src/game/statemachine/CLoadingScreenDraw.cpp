#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"
#include "game/ESimsApp.h"
#include "game/simulator/utility/BString2.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii's names, statics of the screen's file. Nothing here moves the camera.
extern EVec3 s_camEye;    // 0x5252E0
extern EVec3 s_camTarget; // 0x5252F0
extern EVec3 s_camUp;     // 0x525300

// The background, a row of seven windows and a row of seven leaves that light up in turn (Update),
// then the text.
void CLoadingScreen::DrawTopmost(ERC *erc, float alpha)
{
    if (!mInitialized)
        return;
    if (_app.ESimsApp::IsMoviePlaying())
        return;
    E3DWindow &window = *(E3DWindow *)this;
    window.SetProjection(45.0f * _pGfx->mActualScreenYSize / _pGfx->mActualScreenXSize,
                         _pGfx->GetScreenAspect(), 1.0f, 200.0f);
    window.SetLookAt(s_camEye, s_camTarget, s_camUp);
    window.SetViewport(TRect<f32>(0, 0, 1, 1));
    window.Select(erc);
    f32 y;
    _globals.mDefaultShader->Select(erc, 0);
    erc->AlphaTest(false, 5, 0.5f, 0);
    erc->SetBlendMode(0, 1, 0, 1, 0.0f, 0);
    erc->EnableRasterModes(0x40, 0);
    erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(0.85098046f, 0.8352942f, 0.7372549f, alpha), 0.0f);
    erc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    erc->ZTest(true, 2, 0, 0);

    f32 bottom = 0.0f;
    f32 x;
    f32 right;
    f32 scale = 2.0f;
    f32 width = 32.0f * scale;
    f32 height = 16.0f * scale;
    f32 gap = 20.0f * scale;
    if (mWindowShader) {
        f32 start = -(32.0f * scale + gap) * 0.25f;
        for (int i = 0; i < 7; i++) {
            ((ERShader *)mWindowShader)->Select(erc, 0);
            x = (start + i * width + i * gap) * (1.0f / 640.0f);
            y = 0.6f;
            right = x + width * (1.0f / 640.0f);
            bottom = y + height * (1.0f / 448.0f);
            erc->Rect(EVec2(x, y), EVec2(right, bottom), EVec2(0, 1),
                      EVec2(1, 0), EVec4(1.0f, 1.0f, 1.0f, mPulses[2 * i]), 0.0f);
            erc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
            erc->ZTest(true, 2, 0, 0);
        }
    }
    if (mLeafShader) {
        f32 start = (32.0f * scale + gap) * 0.25f;
        for (int i = 0; i < 7; i++) {
            ((ERShader *)mLeafShader)->Select(erc, 0);
            x = (start + i * width + i * gap) * (1.0f / 640.0f);
            y = 0.7f;
            right = x + width * (1.0f / 640.0f);
            bottom = y + height * (1.0f / 448.0f);
            erc->Rect(EVec2(x, y), EVec2(right, bottom), EVec2(0, 1),
                      EVec2(1, 0), EVec4(1.0f, 1.0f, 1.0f, mPulses[2 * i + 1]), 0.0f);
            erc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
            erc->ZTest(true, 2, 0, 0);
        }
    }
    erc->SetAlpha(1.0f);
    window.SetOrthoProjection(0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1000.0f);
    if (mShowText) {
        BString2 text;
        text = GetLoadString();
        _globals.mFont->Select(erc);
        _globals.mFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, alpha));
        _globals.mFont->SetSize(16.0f, 1.0f, 1);
        _globals.mFont->DrawDs(erc, text.c_str(), EVec2(0.5f, 0.85f), (EFontAlignX)2, (EFontAlignY)2, 0,
                               2.0f, alpha, 1);
        erc->SetAlpha(1.0f);
    }
}
