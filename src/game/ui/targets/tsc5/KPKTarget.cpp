#include "game/ui/targets/tsc5/KPKTarget.h"
#include "game/ui/core/UITables.h"
#include "game/AptParagraph.h"
#include "engine/graphics/ERFont.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIRouter.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";

// The movie polls the pad through this: KPK_left, KPK_right and KPK_bs act and say whether they did.
int KPKTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (!mWaiting)
        return (int)result;
    if (varcmp("KPK_more", name)) {
        strcpy(result, (int)ewcslen(mTyped) == mMaxLength ? sZero : sOne);
    } else if (varcmp("KPK_left", name)) {
        bool moved = false;
        if (mCursor != 0) {
            mCursor--;
            moved = true;
            MakeDisplayString();
        }
        strcpy(result, moved ? sOne : sZero);
    } else if (varcmp("KPK_right", name)) {
        bool moved = false;
        if (ewcslen(mTyped) > (u32)mCursor) {
            mCursor++;
            moved = true;
            MakeDisplayString();
        }
        strcpy(result, moved ? sOne : sZero);
    } else if (varcmp("KPK_bs", name)) {
        bool erased = false;
        if (ewcslen(mTyped) != 0) {
            unsigned long left = 0xFF - mCursor;
            if (mCursor != 0)
                ewcsncpy(&mTyped[mCursor - 1], &mTyped[mCursor], left);
            erased = true;
            if (mCursor != 0)
                mCursor--;
            MakeDisplayString();
        }
        strcpy(result, erased ? sOne : sZero);
    } else if (varcmp("KPK_valid", name)) {
        bool valid = false;
        int length = mMaxLength;
        if (field_0x54c) {
            length = ewcslen(mTyped);
            if (length == 0)
                length = 8;
        }
        if (length == (int)ewcslen(mTyped))
            valid = true;
        strcpy(result, valid ? sOne : sZero);
    } else if (varcmp("KPK_exists", name) || varcmp("K2Y_exists", name)) {
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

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

// KPK_add types a character at the cursor. KPK_exit accepts the code, or says it is wrong.
void KPKTarget::SetVariable(const char *name, const char *value)
{
    if (!mWaiting)
        return;
    if (strcmp("KPK_add", name) == 0) {
        if ((int)ewcslen(mTyped) < mMaxLength) {
            int i = 0;
            u16 add[2] = { 0 };
            UTF8ToUCS2((char *)value, 1, add);
            u16 text[0x100] = { 0 };
            for (; i < 256; i++)
                text[i] = 0;
            u16 *in = mTyped;
            u16 *out = text;
            i = 0;
            int length = ewcslen(in);
            while (length != 0 && i < length && i < mCursor) {
                *out++ = *in++;
                i++;
            }
            ewcscat(out, add);
            if (i < length)
                ewcscat(out, in);
            ewcscpy(mTyped, text);
            mCursor++;
            MakeDisplayString();
        }
    } else if (strcmp("KPK_quit", name) == 0) {
        InvokeRouterCancelCommand();
    } else if (strcmp("KPK_exit", name) == 0) {
        if (mValidate && mValidate(mTyped)) {
            ewcscpy(mResult, mTyped);
            InvokeRouterAcceptCommand();
            mDone = true;
        } else {
            CreateInvalidCodeDialog();
        }
    } else if (strcmp("KPK_done", name) == 0) {
        mDone = true;
    }
}

// A draw callback: the typed code, centred, in the largest size from 14 down that fits.
void KPKTarget::DrawUserText(ERC *rc, const structDrawCBparams *params)
{
    AptParagraph paragraph;
    EVec4 colour(0.20703125f, 0.24609375f, 0.60546875f, 1.0f);
    EVec2 origin(params->mMin->x, params->mMin->y);
    EVec2 bounds(params->mMax->x, params->mMax->y);
    origin.x = -50.0f;
    bounds.x = 690.0f;
    f32 scale = 0.2f;
    f32 width = params->mMax->x - params->mMin->x;
    width *= 1.0f - scale;
    f32 fontSize = 14.0f;
    paragraph.Build(origin, bounds, fontSize, colour, AptParagraph::kAlignment2, mUserText);
    while (paragraph.GetPrintWidth() > width && fontSize > 9.0f) {
        fontSize -= 0.2f;
        paragraph.Build(origin, bounds, fontSize, colour, AptParagraph::kAlignment2, mUserText);
    }
    EMat4 matrix;
    matrix.Id();
    matrix.PostScale(1.0f + scale, 1.0f, 1.0f);
    matrix.PostTranslate(-320.0f * scale, 0.0f, 0.0f);
    _globals.mFont->SetColor(colour);
    paragraph.Draw(rc, &matrix, params->mMultiply, params->mAdd);
}
