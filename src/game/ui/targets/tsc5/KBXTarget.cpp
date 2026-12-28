#include "game/ui/targets/tsc5/KBXTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/targets/s2c/K2YTarget.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"
#include "game/AptViewer.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAMBIENT.h"

// The game's empty string (0x4CF898) is shared with other files of the unity build.
static const u16 sEmpty[] = { 0 };

// K2Y_done closes the keyboard; with "next" the typed text becomes the Sim's first name and the
// last name is cleared.
void KBXTarget::SetVariable(const char *name, const char *value)
{
    if (UIObjectBase::varcmp("K2Y_done", name)) {
        DestroyKeyboard();
        if (UIObjectBase::varcmp("next", value)) {
            if (m_spNeighbor != 0) {
                m_spNeighbor->GetSelector()->SetUserName(BString2(mText));
                m_spNeighbor->GetSelector()->SetUserLastName(BString2(sEmpty));
            }
            EndDialog(true);
        } else {
            EndDialog(false);
        }
    }
}

// The tree that opened the keyboard gets 1 when a name was accepted, then the flow goes back
// to state 10.
void KBXTarget::EndDialog(bool accepted)
{
    // Wii: SetOverrideDialogReturnCode(accepted != 0), inlined. A 64-bit code set to 1 over
    // a 0 gives the game's li 1; movz; the ternary, an int and an if/else all branch.
    long code = 0;
    if (accepted)
        code = 1;
    cXObject::overrideDialogReturnCode = code;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
}

// A member-function pointer to it sits beside "cas_confirm_cancel" (0x4D3210). PS2 inlines
// EndDialog(false) here.
void KBXTarget::TryQuit_DialogSelectionCallback(int selection)
{
    if (selection == 1) {
        LaunchKeyboard();
    } else {
        cXObject::overrideDialogReturnCode = 0;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
    }
}

void KBXTarget::DestroyKeyboard()
{
}

// An empty string for Apt, whatever the name. The length is taken and dropped, as on the Wii.
int KBXTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x80);
    memset(value, 0, 0x80);
    strlen(value);
    return (int)value;
}

// Clears a 0x2000-byte buffer it never uses, as on the Wii.
KBXTarget::~KBXTarget()
{
    UIObjectBaseClean();
    UIObjectBase::popAptButtonFilter(mFilter);
    delete mChild;
    mChild = 0;
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "KBXTarget::~KBXTarget");
    m_spNeighbor = 0;
}

int KBXTarget::GetLocalizable(const char *name)
{
    u16 buffer[0x1000];
    memset(buffer, 0, sizeof(buffer));
    return 0;
}

// The keyboard screen keeps the front end's ambient sounds going.
void KBXTarget::Update()
{
    UIAMBIENT::Instance()->UpdateAmbientSounds();
}

void KBXTarget::SetNeighborToBeNamed(Neighbor *neighbor)
{
    m_spNeighbor = neighbor;
}

KBXTarget::KBXTarget() : mFilter(0), field_0x124(0), mChild(0)
{
    UI_OBJECT_FUNCTORS(KBXTarget);
    mBankName = "KBXTarget";
    UIObjectBaseInit();
    InstallSetVariableCommand("K2Y_done");
    mFilter = pushAptButtonFilterALL("KBXTarget");
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "KBXTarget::KBXTarget");
    mChild = new K2YTarget;
    LaunchKeyboard();
}

// Starts the keyboard child on the Sim's name, or on a pet's default name when it still has the
// player's.
void KBXTarget::LaunchKeyboard()
{
    if (mChild) {
        K2YTarget::KeyboardWorkOrder orders[1];
        orders[0].mName = "enter_chimp_name";
        const u16 *name = m_spNeighbor->GetSelector()->GetUserName().c_str();
        if (ewcscmp(name, _globals.GetNewUIString("default_player1_first_name", 0)) == 0) {
            if (m_spNeighbor->mPerson->IsMale())
                orders[0].mText = _globals.GetNewUIString("default_pet_name_male", 0);
            else
                orders[0].mText = _globals.GetNewUIString("default_pet_name_female", 0);
        } else {
            orders[0].mText = m_spNeighbor->GetSelector()->GetUserName().c_str();
        }
        orders[0].mResult = mText;
        ((K2YTarget *)mChild)->StartUp(orders, 1, (K2YTarget::K2Y_INPUT_MAXIMUM)1);
        ((K2YTarget *)mChild)->SetRouterCompletionString("K2Y_done");
    }
}
