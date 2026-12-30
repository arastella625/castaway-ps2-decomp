#include "game/ui/core/HelpDialog.h"
#include "common/StringFunctions.h"
#include "common/EGlobal.h"

HelpDialog::HelpDialog()
{
    mCallback = 0;
    mOpen = false;
}

HelpDialog::~HelpDialog()
{
}

bool HelpDialog::SpawnHelpDialog(const char *name, HelpDialogCallback *callback, bool a, const char *b)
{
    char title[256];
    char body[256];

    Sprintf(title, "%s_title", name);
    Sprintf(body, "%s_body", name);
    return SpawnHelpDialog(title, body, callback, a, b);
}

void HelpDialog::SelectionCallback(int selection)
{
    mOpen = 0;
    if (mCallback)
        mCallback->onHelpDialogSelection(selection);
}

// `a`: the texts are looked up in the UI strings instead of the PDA's. `b` is the button's text;
// without one it is "close_help".
bool HelpDialog::SpawnHelpDialog(const char *title, const char *body, HelpDialogCallback *callback, bool a,
                                 const char *b)
{
    if (mOpen)
        return false;
    mCallback = callback;
    mOpen = true;
    if (mConfig) {
        field_0x5a = 0x40;
        field_0x58 = 0x40;
        field_0x44 = 0x8E35EC90;
    } else {
        field_0x5a = 0;
        field_0x58 = 0;
    }
    if (a)
        field_0x30 = _globals.GetNewUIString(title, 0);
    else
        field_0x30 = _globals.GetPDAString(title);
    if (a)
        field_0x2c = _globals.GetNewUIString(body, 0);
    else
        field_0x2c = _globals.GetPDAString(body);
    if (!b) {
        field_0x34 = _globals.GetNewUIString("close_help", 0);
        field_0x24 = 1;
    } else {
        field_0x34 = _globals.GetNewUIString(b, 0);
        field_0x24 = 0;
    }
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x4 = 0;
    field_0x8 = 3;
    field_0x10 = 1;
    field_0x14 = 1;
    field_0xc = 0;
    mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this, &HelpDialog::SelectionCallback);
    mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &HelpDialog::ZeroInputCallback);
    mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &HelpDialog::DialogClosedCallback);
    field_0x8c = "Help Dialog";
    SpawnDialog();
    mConfig = false;
    return true;
}
