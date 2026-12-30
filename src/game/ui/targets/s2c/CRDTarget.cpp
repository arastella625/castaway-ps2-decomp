#include "game/ui/targets/s2c/CRDTarget.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/EWindow.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "engine/graphics/EGraphics.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/core/UIScreenManager.h"

// Loads the credits screen (0x31) and fades it in from a darkened background.
void CRDTarget::ShowCredits()
{
    field_0x94 = true;
    mPhotoShown = false;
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
    mPhotoFrame = 0;
}

void CRDTarget::HidePhoto() const
{
    UIReflow reflow;
    reflow.ResetVisibility("CRD_photo", false);
}

void CRDTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("CRD_show_callback", name) == 0) {
        mTweening = false;
        StartCredits();
    } else if (strcmp("CRD_hide_callback", name) == 0) {
        mTweening = false;
        if (mOwner)
            mOwner->SetVariable("CRD_Completed", "0");
    } else if (strcmp("CRD_end_credits", name) == 0) {
        HideCredits();
    } else if (strcmp("CRD_X_BUTTON", name) == 0) {
        HideCredits();
    }
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int CRDTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("CRD_exists", name) == 0) {
        mExists = true;
        strcpy(result, sLoaded);
    } else if (strcmp("CRD_credits_done", name) == 0) {
        Sprintf(result, "%d", mEnded);
    } else if (strcmp("CRD_flipbook_mode", name) == 0) {
        Sprintf(result, "%d", 0);
    }
    strlen(result);
    return (int)result;
}

// Same as FCMTarget's: no strings of its own, only the quickdata substitution.
int CRDTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

void CRDTarget::Draw(ERC *rc)
{
}

// While the cheat-4 photo is up it slides from x 640 to -1600 over 3600 frames, then hides.
// The Wii divides by 3600; PS2 multiplies by its reciprocal (0x3991A2B4).
void CRDTarget::Update()
{
    if (!mExists || !field_0x94)
        return;
    bool cheat = _globals.IsPlayerCheatOn(4);
    if (cheat != mCheat) {
        mPhotoShown = !mPhotoShown;
        if (mPhotoShown)
            ShowPhoto();
        else
            HidePhoto();
        mCheat = cheat;
    }
    if (!mPhotoShown)
        return;
    f32 t = mPhotoFrame++ * (1.0f / 3600.0f);
    if (t > 1.0f) {
        mPhotoShown = false;
        HidePhoto();
        return;
    }
    int x = (int)((1.0f - t) * 640.0f + t * -1600.0f);
    UIReflow reflow;
    reflow.ResetPosition("CRD_photo", x, 24);
}

CRDTarget::~CRDTarget()
{
    UIObjectBase::popAptButtonFilter(mFilter);
    if (mPhotoShown) {
        HidePhoto();
        mPhotoShown = false;
    }
    if (mWindow) {
        delete mWindow;
        mWindow = 0;
    }
    if (mState)
        EndCredits();
    if (mShown)
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x31);
    UIObjectBaseClean();
}

// Wii: EWindow's operator new, inlined here.
inline void *EWindow::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

CRDTarget::CRDTarget(UIObjectBase *owner)
    : mExists(false), mShown(false), mTweening(false), field_0x94(false), mOwner(owner)
{
    UI_OBJECT_FUNCTORS(CRDTarget);
    mBankName = "CRDTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallDraw((UIDrawTable::DrawTablePriority)0x19);
    InstallGetVariableCommand("CRD_exists");
    InstallGetVariableCommand("CRD_credits_done");
    InstallGetVariableCommand("CRD_flipbook_mode");
    InstallSetVariableCommand("CRD_show_callback");
    InstallSetVariableCommand("CRD_hide_callback");
    InstallSetVariableCommand("CRD_start_credits");
    InstallSetVariableCommand("CRD_end_credits");
    InstallSetVariableCommand("CRD_X_BUTTON");
    Install2DObject("CRD_background", 0x20B8427D, 0);
    Install2DObject("CRD_team1", 0x303F738C, 0);
    Install2DObject("CRD_team2", 0xA9362236, 0);
    Install2DObject("CRD_team3", 0xDE3112A0, 0);
    Install2DObject("CRD_team4", 0x40558703, 0);
    if (mEnabled) {
        mUserDrawFunctor = new UIUserDrawCBTable::Functor((CBFunctorBase::DummyInit *)0);
        *mUserDrawFunctor = makeFunctor((UIUserDrawCBTable::Functor *)0, *this, &CRDTarget::ScrollingCallback);
        mUserDrawTable->InstallEntry("CRD_credits_box", mUserDrawFunctor, mBankName);
    }
    mFilter = pushAptButtonFilterALL("Credits - CRDTarget");
    mEnded = false;
    mState = 0;
    mStartTime = 0.0f;
    field_0xac = 0.4f;
    mSurface = 0;
    field_0xd0 = 0;
    mTexture = 0;
    mShader = 0;
    mText = 0;
    field_0xb8 = 0.0f;
    field_0xb0 = 1.0f;
    field_0xb4 = 0;
    mCheat = false;
    mWindow = new EWindow;
}
