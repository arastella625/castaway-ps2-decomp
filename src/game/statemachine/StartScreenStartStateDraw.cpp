#include "game/statemachine/StartScreenStartState.h"
#include "game/statemachine/TheSimsStartScreenStateMachine.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"

// Set by a static initialiser at 0x26E8B0. Names ours.
extern EVec4 s_pressStartColor; // 0x511300
extern EVec2 s_pressStartPos;   // 0x511310

inline void StartScreenVars::DrawPressStart(ERC *erc) const
{
    ERFont *font = _globals.mFont;
    if (!mBlinkOn)
        return;
    font->SetSize(25.0f, 1.0f, true);
    font->Select(erc);
    font->SetColor(s_pressStartColor);
    ELocString text = _globals.GetNewUIString("press_start_ps2", 0);
    font->DrawDs(erc, text, s_pressStartPos, (EFontAlignX)2, (EFontAlignY)0, 0, 2.0f, 1.0f, true);
}

void StartScreenStartState::Draw(ERC *erc)
{
    if (mBackground) {
        ((ERShader *)mBackground)->Select(erc, 0);
        erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
    }
    if (mLogo) {
        ((ERShader *)mLogo)->Select(erc, 0);
        erc->Rect(EVec2(0.19999999f, 0.23571426f), EVec2(0.8f, 0.66428572f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
    }
    if (s_pVars->field_0x34 >= 4.0f) {
        s_pVars->field_0x34 = 4.0f;
        s_pVars->DrawPressStart(erc);
    }
}
