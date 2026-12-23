#include "game/ui/targets/tsc5/KPKTarget.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIRouter.h"

void KPKTarget::InvokeRouterAcceptCommand()
{
    if (mCommand != 0) {
        mWaiting = false;
        _globals.mRouter->SetVariable(mCommand, "next");
    }
}

void KPKTarget::InvokeRouterCancelCommand()
{
    if (mCommand != 0) {
        mWaiting = false;
        _globals.mRouter->SetVariable(mCommand, "prev");
    }
}

// Not matched: 3 of 17 words (dr.ps1). A warning with one "ok" button and no callback; the
// flag is the dialog's own (+0x94 in it, Wii +0xA0), set from outside as on the Wii. The game
// stores the flag after loading the three strings' high halves and adds 0x90 to `this` after
// the first string's low half; this build stores right after the first `lui`. Tried: the
// dialog through a local pointer (7 words), the flag as an int and through a volatile, a
// static array for the title, the strings in locals, the store as a comma expression in each
// argument (all 5), and the store and call inside an inline taking the dialog, the target or
// a member (16: the inline copies `this` first, though it does move the store late).
#ifdef NON_MATCHING
void KPKTarget::CreateInvalidCodeDialog()
{
    mDialog.mConfig = true;
    mDialog.SpawnHelpDialog("warning", "cap_msg_code_invalid", 0, true, "ok");
}
#endif

// The header and the typed code, with the UI database's substitutions made.
int KPKTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    *text = 0;
    if (!mWaiting)
        return (int)text;
    if (strcmp("KPK_user_text", name) == 0)
        ewcscpy(text, mUserText);
    else if (strcmp("KPK_header", name) == 0)
        ewcscpy(text, mHeader);
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * 2);
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

static const u16 sDash[] = {'-', 0};
static const u16 sCursor[] = {'<', 0};

// What is typed with a dash after every fourth character, and the cursor or the prompt in it.
void KPKTarget::MakeDisplayString()
{
    u16 dash[8];
    int count = 0;
    ewcscpy(dash, sDash);
    int dashLength = ewcslen(dash);
    int i;
    for (i = 0; i < 256; i++)
        mUserText[i] = 0;
    u16 *out = mUserText;
    u16 *in = mTyped;
    i = 0;
    int length = ewcslen(in);
    while (length != 0 && i < length && i < mCursor) {
        *out++ = *in++;
        i++;
        count++;
        if (i < length && !mNoGroups && count % 4 == 0) {
            ewcscpy(out, dash);
            out += dashLength;
        }
    }
    if (i < mMaxLength && mPrompt.entry != 0) {
        ewcscat(out, mPrompt);
        out += ewcslen(mPrompt);
    }
    if (i < length) {
        u16 cursor[32];
        ewcscpy(cursor, sCursor);
        ewcscat(out, cursor);
        out += ewcslen(cursor);
        while (i < length) {
            *out++ = *in++;
            i++;
            count++;
            if (i < length && !mNoGroups && count % 4 == 0) {
                ewcscpy(out, dash);
                out += dashLength;
            }
        }
    }
}
