#include "game/ui/targets/s2c/ITBTarget.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/Interaction.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIReflow.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

// Wii: ewcslen__FPCUs (base/core).

ITBTarget::~ITBTarget()
{
    if (mText) {
        delete mText;
        mText = 0;
    }
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x40);
    UIObjectBaseClean();
}

void ITBTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("ITB_finish_text_callback", name) == 0) {
        mTyping = false;
    } else if (strcmp("ITB_show_text_callback", name) == 0) {
        mState = 4;
        UIReflow reflow;
        reflow.OpenTweenBlock("ITB_text", 0x7d, 0, "NO_CALLBACK");
        reflow.Tween_Alpha(0xff);
        reflow.SubmitTweenBlock();
    } else if (strcmp("ITB_show_bubble_callback", name) == 0) {
        mState = 2;
    } else if (strcmp("ITB_show_big_bubble_callback", name) == 0) {
        mState = 3;
    } else if (strcmp("ITB_hide_callback", name) == 0) {
        mTyping = false;
        mShown = false;
    }
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int ITBTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("ITB_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

int ITBTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("ITB_text", name) == 0)
        ewcscpy(text, mText->c_str());
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Counts the reading time down by a thirtieth a call; at 0 the balloon goes, unless its text is
// still being typed.
void ITBTarget::UpdateIntroThoughtBalloon()
{
    if (mReadTime > -60.0f) {
        mReadTime -= 0.033333335f;
        if (mShown && !mTyping && mReadTime < 0.0f)
            mHideRequested = false;
    }
}

f32 ITBTarget::GetUserReadTime()
{
    return mReadTime;
}

static const u16 sText[] = { 't', 'e', 'x', 't', 0 };

// Wii: BString2's operator new, inlined here.
inline void *BString2::operator new(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }

ITBTarget::ITBTarget() : mLoaded(false), mShown(false), mTyping(false), mHideRequested(false), mReadTime(15.0f)
{
    UI_OBJECT_FUNCTORS(ITBTarget);
    mBankName = "ITBTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("ITB_exists");
    InstallSetVariableCommand("ITB_hide_callback");
    InstallSetVariableCommand("ITB_show_bubble_callback");
    InstallSetVariableCommand("ITB_show_big_bubble_callback");
    InstallSetVariableCommand("ITB_show_text_callback");
    InstallSetVariableCommand("ITB_finish_text_callback");
    InstallGetLocalizableCommand("ITB_text");
    Install2DObject("ITB_text_shdr", 0x63985181, 0);
    Install2DObject("ITB_bubble_shdr", 0x16E15214, 0);
    Install2DObject("ITB_bubble_shdr2", 0x16E15214, 0);
    Install2DObject("ITB_message_shdr", 0x16E15214, 0);
    mText = new BString2;
    mText->assign(sText);
    mState = 0;
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x40);
}
