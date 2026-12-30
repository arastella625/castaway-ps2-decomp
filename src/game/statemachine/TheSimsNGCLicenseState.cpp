#include "game/statemachine/TheSimsNGCLicenseState.h"
#include "game/statemachine/StateMachine.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"

TheSimsNGCLicenseState::~TheSimsNGCLicenseState()
{
}

void TheSimsNGCLicenseState::Startup()
{
    OwnerSetNextState(3, 0.0f);
}

void TheSimsNGCLicenseState::Shutdown()
{
    do {
        if (mFont) {
            mFont->DelRef();
            mFont = 0;
        }
    } while (0);
}

// Fades in for half a second, out after two, and moves on after three.
void TheSimsNGCLicenseState::Update(float seconds)
{
    if (GetStateMachine()->GetTimeInState() < 2.0f) {
        if (mAlpha < 1.0f)
            mAlpha += 2.0f * GetStateMachine()->mFrameDeltaTime;
    } else if (mAlpha > 0.0f) {
        mAlpha -= 2.0f * GetStateMachine()->mFrameDeltaTime;
    } else {
        mAlpha = 0.0f;
        if (GetStateMachine()->GetTimeInState() > 3.0f)
            OwnerSetNextState(3, 0.0f);
    }
}

// Wii: ERFont::Draw for 16-bit text, a function there.
static inline void DrawWide(ERFont *font, ERC *erc, const u16 *text, const EVec2 &pos, EFontAlignX alignX,
                            EFontAlignY alignY)
{
    font->DoDrawAlign(erc, (void *)text, true, pos, alignX, alignY, 0, 0, (EFontMatrixType)0, 0, true);
}

void TheSimsNGCLicenseState::Draw(ERC *erc)
{
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), _BLACK, 0.0f);
    mFont->Select(erc);
    mFont->SetSize(24.0f, 1.0f, true);
    mFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));
    DrawWide(mFont, erc, mText, EVec2(0.5f, 0.4f), (EFontAlignX)2, (EFontAlignY)2);
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(0.0f, 0.0f, 0.0f, 1.0f - mAlpha), 0.0f);
}
