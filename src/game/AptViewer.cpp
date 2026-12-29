#include "game/AptViewer.h"
#include "AptValueFactory.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/GameData.h"
#include "engine/core/EClockMan.h"

// Wii's names (code/Apt).
void AptLoadAnimation(const char *file, const char *target); // 0x3618F0
void AptUpdate(u32 ms);                                      // 0x362EF0

void AptViewer::CallFunction(char *name, char *result, char *target, int count, ...) const
{
}

AptViewer::AptViewer()
{
    mLoaded = 0;
    field_0x354 = 0;
    field_0x374 = 0.0f;
    field_0x378 = 0.0f;
    field_0x39c = 0;
    mAllowControllerReading = 1;
    mUseButtonFilters = 1;
    mController = -1;
    mClock = new EClock;
    _pClockMan->Start(mClock);
    gAptOptFlags |= 2;
    field_0x400 = 0;
    field_0x404 = 0;
    field_0x408 = 0;
    field_0x40c = 0;
}

// Up to five of the string arguments go to NewCallFunction2 as an array. On the EE's EABI the
// unnamed integer arguments arrive in the argument registers left over after count, which the
// prologue saves 8 bytes apart just below the caller's stack arguments; this is GCC 2.95's
// va-mips.h va_start for EABI written out (no stdarg header in this build).
void AptViewer::NewCallFunction(const char *name, char *result, const char *target, int count, ...)
{
    if (mLoaded) {
        const char *args[5];
        char *next = (char *)__builtin_next_arg(count) - (8 - 5) * 8; // 5 registers used by named arguments
        int i;
        for (i = 0; i < count && i < 5; i++)
            args[i] = *(const char **)((next += 8) - 8);
        NewCallFunction2(name, result, target, i, args);
    }
}

AptValue *loadVariables(const char *url)
{
    return AptValueFactory::CreateString("company=E%20A&game=sims&function=loadVariables");
}

AptValue *loadVariablesNULL()
{
    return AptValueFactory::CreateString("loadVariablesNULL");
}

bool GetAptAuxAsyncFlashLoadQueueEmpty()
{
    return bAptAuxAsyncFlashLoadQueueEmpty;
}

// Loads nothing over the running movie, then lets Flash settle for two and a half seconds.
void AptViewer::UnLoad()
{
    if (mLoaded) {
        AptLoadAnimation("", "_level0");
        AptUpdate(500);
        AptUpdate(500);
        AptUpdate(500);
        AptUpdate(500);
        AptUpdate(500);
        mLoaded = 0;
    }
}

int AptViewer::NewReadController(int, bool, int, bool)
{
    for (int i = 0; i < 2; i++) {
        if (_pCtrlMan->GetPlayerMapped() && _pCtrlMan->GetPlayerControllerIndex() == i)
            OnePlayerReadController(0, i);
        else if (mController != -1)
            OnePlayerReadController(mController, i);
    }
    return 0;
}

u32 AptViewer::PushAptButtonFilter(const char *name)
{
    if (!mUseButtonFilters)
        return 0;
    int i = mButtonFilter;
    u32 id = 0;
    if (i < 10) {
        EController *controller = GetPlayersController();
        if (controller) {
            if (mButtonFilters[i].mId)
                i++;
            mButtonFilter = i;
            id = controller->AddFilter(0, name, 100);
            mButtonFilters[i].mId = id;
            mButtonFilters[i].mName = name;
        }
    }
    return id;
}

void AptViewer::AddCmdToAptButtonFilter(u32 id, ECTRL_CMD cmd)
{
    if (mUseButtonFilters && cmd < 0x3b) {
        EController *controller = GetPlayersController();
        if (controller)
            controller->AddCmdToFilter(id, cmd);
    }
}

void AptViewer::RemoveCmdFromAptButtonFilter(u32 id, ECTRL_CMD cmd)
{
    if (mUseButtonFilters && cmd < 0x3b) {
        EController *controller = GetPlayersController();
        if (controller)
            controller->RemoveCmdFromFilter(id, cmd);
    }
}

u32 AptViewer::GetCurrentAptButtonFilter() const
{
    if (!mUseButtonFilters)
        return 0xffffffff;
    return mButtonFilters[mButtonFilter].mId;
}

// The player's pad, or before one is chosen the pad in use. The second pad doesn't count while
// _gd + 0x40 is set, which the Wii doesn't test.
EController *AptViewer::GetPlayersController() const
{
    EController *controller = 0;
    if (_pCtrlMan->GetPlayerMapped()) {
        controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    } else {
        int pad = _pCtrlMan->FindActiveController();
        if (pad != -1 && (pad == 0 || (pad == 1 && _gd.field_0x40 == 0)))
            controller = _pCtrlMan->GetController(pad);
    }
    return controller;
}

int AptViewer::AllowControllerReading(bool allow)
{
    int old = mAllowControllerReading;
    mAllowControllerReading = allow;
    return old;
}

#ifdef NON_MATCHING
// 3 of 44 words differ, in the one-byte case: the game masks the byte it has already loaded, this
// version loads it again. Tried: char, u8, u16 and u32 for the byte, the mask written out, a test
// against 0x7f, and the byte's variable reused for the wide character.
// Up to three bytes a character. A byte that starts none stops the loop for good.
// BUG: that hangs, and the end is not checked inside a character.
void UTF8ToUCS2(char *text, int length, u16 *out)
{
    char *in = text;
    while (in < text + length) {
        u32 c = (u8)*in;
        if (*in >= 0) {
            *out++ = (u8)*in;
            in++;
        } else if ((c & 0xe0) == 0xc0) {
            *out++ = (in[1] & 0x3f) | ((c & 0x1f) << 6);
            in += 2;
        } else if ((c & 0xf0) == 0xe0) {
            *out++ = (in[2] & 0x3f) | (((c & 0xf) << 12) | ((in[1] & 0x3f) << 6));
            in += 3;
        }
    }
}
#endif
