#include "game/ui/targets/cas/CAFTarget.h"
#include "common/EGlobal.h"
#include "game/PlumbBob.h"
#include "game/UIDB.h"

extern "C" void srand(unsigned int seed);
u32 GetClockCycleCount();

CAFTarget::CAFTarget(bool a)
    : mSimStates(0), mRenderers(0), mSelectedSlot(0), field_0xd0(0), field_0xd4(0),
      mPreviousStates(static_cast<const eastl::allocator &>(eastl::allocator())), mUnloadingScreen((UIScreenID)0),
      field_0xfc(0), mFlags(0), mCAFMode((eCAFMode)0), mDialogMode(0), mCASTarget(0), field_0x3ac(0), mScene(0),
      mButtonFilter(0), mPlumbBob(0), mSelection(0)
{
    UI_OBJECT_FUNCTORS(CAFTarget);
    mBankName = "CAFTarget";
    UIObjectBaseInit();
    mSimStates = new CasSimState *[NghResFile::GetNumSimsPerFamily()];
    memset(mSimStates, 0, sizeof(mSimStates));
    mRenderers = new CasSimRenderer *[NghResFile::GetNumSimsPerFamily()];
    memset(mRenderers, 0, sizeof(mRenderers));
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("CAF_exists");
    InstallGetVariableCommand("CAF_FamState");
    InstallGetVariableCommand("CAF_ToHighlight");
    InstallGetVariableCommand("CAF_AllowInput");
    InstallSetVariableCommand("CAF_SQUARE_BUTTON");
    InstallSetVariableCommand("CAF_Cancel");
    InstallSetVariableCommand("CAF_Highlight");
    InstallSetVariableCommand("CAF_Accept");
    InstallSetVariableCommand("CAF_HideCallout");
    InstallSetVariableCommand("CAF_RefreshCallout");
    InstallSetVariableCommand("CAF_ShowCallout");
    InstallSetVariableCommand("KPK_CAF_done");
    InstallSetVariableCommand("CAF_SelectorModeLoaded");
    InstallGetLocalizableCommand("CAF_Selection");
    InstallAudio("CAF_SndCancel", 0x2AAFF358);
    InstallAudio("CAF_SndTabChanged", 0x6BBC4ACB);
    InstallAudio("CAF_SndBrowse", 0xD2EA5CE5);
    InstallAudio("CAF_SndError", 0x6E2778B7);
    InstallAudio("CAF_SndHit", 0xE5C52C1A);
    field_0xd8[0] = 0;
    field_0xd8[1] = 4;
    field_0xd8[2] = 0;
    field_0xd8[3] = 0;
    mPlumbBob = new PlumbBobModel;
    if (mPlumbBob) {
        mPlumbBob->SetModel(0x6D1F0956);
        mPlumbBob->field_0x20 = 1;
        mPlumbBob->field_0x24 = 1;
        mPlumbBob->mPos = EVec3(0.0f);
        mPlumbBob->mHeight = PlumbBob::s_plumbBobParms.mHeight;
        memset(&mPlumbBobLights, 0, sizeof(mPlumbBobLights));
    }
    Init(a);
    srand(GetClockCycleCount());
    UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", 0));
    UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", 0));
    UIDB::UIDBSetString("FamilyName", _globals.GetNewUIString("default_player1_last_name", 0));
}
