#include "game/GameData.h"
#include "game/ui/targets/s2c/INGTarget.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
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

// The logo's picture for each language that has one of its own.
void EALTarget::InstallCurrentLanguageLogoShader()
{
    switch (_quickdataman.GetCurrentLanguage()) {
    case 0:
    case 1:
        Install2DObject("EAL_loc_txt", 0x45CE148C, 0);
        break;
    case 2:
        Install2DObject("EAL_loc_txt", 0x7AE21B00, 0);
        break;
    case 3:
        Install2DObject("EAL_loc_txt", 0xCB07FC45, 0);
        break;
    case 4:
        Install2DObject("EAL_loc_txt", 0x1419A2FA, 0);
        break;
    case 5:
        Install2DObject("EAL_loc_txt", 0x26C87855, 0);
        break;
    case 6:
        Install2DObject("EAL_loc_txt", 0x4834AC6B, 0);
        break;
    case 7:
        Install2DObject("EAL_loc_txt", 0xCC6A385C, 0);
        break;
    case 8:
        Install2DObject("EAL_loc_txt", 0x4A3A390D, 0);
        break;
    case 9:
        Install2DObject("EAL_loc_txt", 0xD13DFDD1, 0);
        break;
    case 15:
        Install2DObject("EAL_loc_txt", 0x9C7593B4, 0);
        break;
    case 10:
        Install2DObject("EAL_loc_txt", 0xF087D2EC, 0);
        break;
    case 13:
        Install2DObject("EAL_loc_txt", 0x667AAED7, 0);
        break;
    case 20:
        Install2DObject("EAL_loc_txt", 0x63F92A41, 0);
        break;
    }
}
