#include "game/GameData.h"
#include "game/ui/targets/s2c/INGTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIAUDIO.h"

EALTarget::~EALTarget()
{
    UIObjectBaseClean();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x1A);
    popAptButtonFilter(mFilter);
}

int EALTarget::IsDone()
{
    return mDone;
}

// An array, not a literal, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";

extern "C" void *memset(void *to, int value, unsigned int size);

// EAL_start plays the logo's sound and EAL_end finishes the state. The select, circle and
// cancel buttons do nothing; square clears the word at 0x98, which nothing read so far uses.
void EALTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("EAL_start", name) == 0) {
        UIAUDIO::Instance()->PlaySound(0xaa830a86);
    } else if (strcmp("EAL_end", name) == 0) {
        mDone = 1;
    } else if (strcmp("EAL_select", name) == 0) {
    } else if (strcmp("EAL_circle", name) == 0) {
    } else if (strcmp("EAL_cancel", name) == 0) {
    } else if (strcmp("EAL_square", name) == 0) {
        field_0x98 = 0;
    }
}

int EALTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x80);
    memset(result, 0, 0x80);
    if (strcmp("EAL_exists", name) == 0) {
        mLoaded = 1;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

// Clears a buffer it never uses.
int EALTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    return 0;
}

void EALTarget::Update()
{
}

EALTarget::EALTarget() : mFilter(0), mLoaded(0), mDone(0), field_0x98(0)
{
    UI_OBJECT_FUNCTORS(EALTarget);
    mBankName = "EALTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("EAL_exists");
    InstallSetVariableCommand("EAL_start");
    InstallSetVariableCommand("EAL_end");
    InstallSetVariableCommand("EAL_select");
    InstallSetVariableCommand("EAL_cancel");
    InstallSetVariableCommand("EAL_square");
    InstallSetVariableCommand("EAL_circle");
    InstallAudio(ING_SndCancel, 0xAA830A86);
    mFilter = pushAptButtonFilterALL("EALTarget");
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallCurrentLanguageLogoShader();
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x1A);
}
