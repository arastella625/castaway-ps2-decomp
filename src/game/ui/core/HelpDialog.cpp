#include "game/ui/core/HelpDialog.h"
#include "common/StringFunctions.h"

HelpDialog::HelpDialog()
{
    mCallback = 0;
    mOpen = false;
}

HelpDialog::~HelpDialog()
{
}

#ifdef NON_MATCHING
// 7 of 40 words differ, all in the prologue: the game saves s2 before copying the name into
// s1 and saves s0 before ra; the logic, the stack layout (title at sp, body at sp + 0x100)
// and every register match. Tried: a pointer to the body, the parameters copied to locals,
// one two-row buffer, `this->` on the call, the buffers declared in reverse (24 words off) and
// an unrelated static.
void HelpDialog::SpawnHelpDialog(const char *name, HelpDialogCallback *callback, bool a, const char *b)
{
    char title[256];
    char body[256];

    Sprintf(title, "%s_title", name);
    Sprintf(body, "%s_body", name);
    SpawnHelpDialog(title, body, callback, a, b);
}
#endif

void HelpDialog::SelectionCallback(int selection)
{
    mOpen = 0;
    if (mCallback)
        mCallback->onHelpDialogSelection(selection);
}
