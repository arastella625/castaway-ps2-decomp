#include "game/ui/targets/s2c/CRDTarget.h"
#include "common/EGlobal.h"
#include "engine/graphics/EGraphics.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/core/UIScreenManager.h"

// Loads the credits screen (0x31) and fades it in from a darkened background.
void CRDTarget::ShowCredits()
{
    field_0x94 = true;
    field_0x9c = false;
    if (_globals.IsPlayerCheatOn(4))
        mCheat = true;
    else
        mCheat = false;
    if (!mShown && !mTweening) {
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x31);
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("CRD");
        reflow.Reflow_Alpha(0);
        reflow.Reflow_Id("CRD_background");
        reflow.Reflow_ColorOverride(0x77);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("CRD", 250, 0, "CRD_show_callback");
        reflow.Tween_Alpha(255);
        reflow.SubmitTweenBlock();
        mShown = true;
        mTweening = true;
    }
}

// The Wii's version first gives the cursor back (CURTarget); PS2 has no cursor here.
void CRDTarget::HideCredits()
{
    UIReflow reflow;
    if (mShown && !mTweening) {
        reflow.OpenTweenBlock("CRD", 250, 0, "CRD_hide_callback");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();
        mTweening = true;
    }
}

void CRDTarget::StartCredits()
{
    if (mState == 0) {
        mStartTime = _sysclock.GetSec();
    } else if (mState == 1) {
        EndCredits();
        mStartTime = _sysclock.GetSec();
    }
    mState = 1;
    mEnded = false;
}

void CRDTarget::EndCredits()
{
    mEnded = true;
    mState = 0;
    if (mShader) {
        _pGfx->Destroy(mShader);
        mShader = 0;
    }
    if (mTexture) {
        _pGfx->Destroy(mTexture);
        mTexture = 0;
    }
    if (mSurface) {
        _pGfx->Destroy(mSurface);
        mSurface = 0;
    }
    if (mText) {
        delete[] mText;
        mText = 0;
    }
}

void CRDTarget::ShowPhoto()
{
    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("CRD_photo");
    reflow.Reflow_Visibility(true);
    reflow.Reflow_X(640);
    reflow.SubmitReflowBlock();
    field_0x98 = 0;
}

void CRDTarget::HidePhoto() const
{
    UIReflow reflow;
    reflow.ResetVisibility("CRD_photo", false);
}
