#include "game/AptViewer.h"
#include "AptValueFactory.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/GameData.h"
#include "engine/core/EClockMan.h"
#include "engine/core/EApp.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EFontManager.h"
#include "engine/graphics/ERFont.h"
#include "common/EGlobal.h"
#include "common/EString.h"
#include "common/StringFunctions.h"
#include "game/AptAux.h"
#include "game/AptFormat.h"
#include "game/animation/QTimer.h"
#include "game/misc/CDirtyXml.h"
#include "game/UIDB.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/ui/core/UITables.h"

extern QTimer s_qtimerInside;  // 0x513960
extern QTimer s_qtimerOutside; // 0x513968

// Wii's name (code/Apt).
void AptCallFunction(const char *name, char *result, const char *target, int count, ...); // 0x362FD8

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

// The UI objects the movies send messages to: one on PS2, cleared by AptAuxPCEorGL_Initialize.
// Name ours.
extern UIObjectBase *gAptAuxUiObjects[1]; // 0x525C50

int AptAuxPCEorGL_RemoveUiObject(UIObjectBase *object);

// Wii: a function, before the one it calls, so the PS2 inlines this one but not that.
inline UIObjectBase *AptAuxPCEorGL_SetUiObject(UIObjectBase *object)
{
    if (!object)
        return 0;
    AptAuxPCEorGL_RemoveUiObject(object);
    int i = 0;
    for (; i < 1; i++) {
        if (!gAptAuxUiObjects[i]) {
            gAptAuxUiObjects[i] = object;
            break;
        }
    }
    return i ? gAptAuxUiObjects[i - 1] : 0;
}

UIObjectBase *AptViewer::NewSetMessageHandler(UIObjectBase *object) const
{
    return AptAuxPCEorGL_SetUiObject(object);
}

#ifdef NON_MATCHING
// 1 of 33 words differs: the game copies `found`'s register into i (move a2, a3) where ours
// loads zero again. Tried: found as bool, int, u32, s8 and long, i started from found, both
// set in one statement, a while loop and a do loop.
// Wii's name; a real function there, inlined on PS2.
inline int AptAuxPCEorGL_RemoveUiObject(UIObjectBase *object)
{
    bool found = false;
    int i = 0;
    for (; i < 1; i++) {
        if (object == gAptAuxUiObjects[i]) {
            found = true;
            break;
        }
    }
    if (found) {
        for (; i < 0; i++)
            gAptAuxUiObjects[i] = gAptAuxUiObjects[i + 1];
        gAptAuxUiObjects[0] = 0;
    }
    return found;
}

int AptViewer::NewRemoveMessageHandler(UIObjectBase *object) const
{
    return AptAuxPCEorGL_RemoveUiObject(object);
}
#endif

// Calls a function of the movie with up to five strings.
void AptViewer::NewCallFunction2(const char *a, char *b, const char *c, int d, const char *const *e) const
{
    switch (d) {
    case 0:
        AptCallFunction(a, b, c, 0);
        break;
    case 1:
        AptCallFunction(a, b, c, d, e[0]);
        break;
    case 2:
        AptCallFunction(a, b, c, d, e[0], e[1]);
        break;
    case 3:
        AptCallFunction(a, b, c, d, e[0], e[1], e[2]);
        break;
    case 4:
        AptCallFunction(a, b, c, d, e[0], e[1], e[2], e[3]);
        break;
    case 5:
        AptCallFunction(a, b, c, d, e[0], e[1], e[2], e[3], e[4]);
        break;
    }
}

void AptViewer::PopAptButtonFilter(u32 id)
{
    if (mUseButtonFilters && id) {
        EController *controller = GetPlayersController();
        if (controller) {
            int top = mButtonFilter;
            if (top >= 0 && top < 10 && mButtonFilters[top].mId) {
                if (mButtonFilters[top].mId != id) {
                    int i = top;
                    while (--i >= 0) {
                        if (mButtonFilters[i].mId == id)
                            break;
                    }
                    if (i < 0)
                        return;
                    for (; i != top; i++) {
                        mButtonFilters[i].mId = mButtonFilters[i + 1].mId;
                        mButtonFilters[i].mName = mButtonFilters[i + 1].mName;
                    }
                }
                controller->RemoveFilter(id);
                mButtonFilters[top].mId = 0;
                mButtonFilters[top].mName = 0;
                top--;
                if (top >= 0)
                    mButtonFilter = top;
            }
        }
    }
}

void StartItAll()
{
    AptAuxPCEorGL_Initialize(_pGfx->mActualScreenXSize, _pGfx->mActualScreenYSize, 0);
    AptInitParmsT parms;
    parms.mValuesToRelease = 0x8000;
    parms.mObjectStackSize = 0x80;
    parms.mMaxZombies = 10;
    parms.mPrintZombieReferences = true;
    AptInitialize(&parms, _globals.mEnableAptDebugger);
    AptSetXMLImplementor(new CDirtyXmlImpl);
    AptAuxPCEorGL_TimerInit();
}

// Wii: functions there, inline on PS2.
inline void AptAuxPCEorGL_Shutdown()
{
    if (aptClock) {
        delete aptClock;
        aptClock = 0;
    }
    if (gaSavedInputs)
        MainHeap()->Free(gaSavedInputs);
    AptAllocatorShutdown();
    memset(allocStrings, 0, sizeof(allocStrings));
    memset(aFinishedLoads, 0, sizeof(aFinishedLoads));
    nFinishedLoads = 0;
    memset(gLevelInfo, 0, sizeof(gLevelInfo));
    memset(gAptAuxUiObjects, 0, sizeof(gAptAuxUiObjects));
    gpFont->DelRef();
    gpFont = 0;
    PSystemDestroy(&g_pTextParticleSystem);
}

inline void closeFunc()
{
    AptAuxPCEorGL_Shutdown();
    AptShutdown(0);
}

AptViewer::~AptViewer()
{
    UnLoad();
    closeFunc();
    if (mClock) {
        delete mClock;
        mClock = 0;
    }
}

inline f32 QTimer::RealTime()
{
    return _pClockMan->GetSec(&_sysclock);
}

inline f32 QTimer::SetLastTime()
{
    mLast = RealTime();
    return GetLastTime();
}

inline f32 QTimer::LastTime()
{
    return RealTime() - mLast;
}

inline void updateFunc()
{
    AptAuxPCEorGL_TimerStartFrame();
    int ticks = AptAuxPCEorGL_TimerGetTicks();
    if (ticks < 0)
        ticks = 0;
    if (ticks > 0x42)
        ticks = 0x42;
    AptUpdate(ticks);
    _globals.mAptTime += ticks;
}

void AptViewer::UpdateAll()
{
    AptAuxCheckFlashLoadingForBeingDone();
    if (mLoaded) {
        repeatSeconds = s_qtimerOutside.LastTime();
        s_qtimerInside.SetLastTime();
        mMutex.Acquire(0xFFFFFFFF);
        UIUpdateTable::Instance()->ExecuteUpdatesPreFlash();
        updateFunc();
        UIUpdateTable::Instance()->ExecuteUpdatesPostFlash();
        mMutex.Release();
        s_qtimerOutside.SetLastTime();
    }
}

inline void AptAuxPCEorGL_LoadFile(const char *file)
{
    EString path(_pApp->GetMediaPath());
    path += "data/";
    path += "flash/";
    path += file;
    AptLoadAnimation(path.c_str(), "_level0");
}

// Runs Flash until the movie says it is ready.
inline void WaitOn(const char *file)
{
    gbFinishedFlashInit = 0;
    gszFlashInitFile = file;
    do {
        AptAuxCheckFlashLoadingForBeingDone();
        AptUpdate(1);
    } while (!gbFinishedFlashInit);
    gszFlashInitFile = 0;
}

#ifdef NON_MATCHING
// Not measured by the verifier: asm_filter.py stops at WaitOn's loop. It takes it for a short
// one, because it counts 4 lines before the branch and not the nop the assembler puts after
// the first call. With one more call in the loop, every other instruction is the game's.
void AptViewer::Load(const char *file, bool wait)
{
    if (file && *file) {
        if (mLoaded)
            UnLoad();
        AptAuxPCEorGL_LoadFile(file);
        if (wait)
            WaitOn(file);
        strcpy(mFile, file);
        mLoaded = 1;
        AptSetValidFocusButton();
    }
}
#endif

// Turns one controller's commands into Flash's key presses.
int AptViewer::OnePlayerReadController(int player, int pad)
{
    if (!mLoaded)
        return 0;
    if (!mAllowControllerReading)
        return 0;
    if (LoadingScreenStateMachine::LoadInProgressOutOfLine())
        return 0;
    EController *controller = _pCtrlMan->GetController(pad);
    AptInputController input = (AptInputController)(player + 2);
    u32 filter = GetCurrentAptButtonFilter();
    int read = 0;
    int blocked = 0;
    int noAnalog = UIDB::UIDBGetInt("DisableAnalogNavigation");
    if (_gd.mCAFTarget) {
        read = 1;
        blocked = 1;
    } else if (_gd.field_0x48) {
        read = 1;
        blocked = 1;
    } else if (_gd.mHud) {
        read = 1;
    } else if (_globals.mG2D->IsG2DActive() || _gd.field_0x64 || !_gd.mDrawGameStates) {
        read = 1;
    }
    if (read) {
        int up;
        int down;
        int left;
        int right;
        int goUp;
        int goDown;
        int goLeft;
        int goRight;
        if (noAnalog) {
            up = controller->GetCmdPressed(0x2F, filter);
            down = controller->GetCmdPressed(0x30, filter);
            left = controller->GetCmdPressed(0x31, filter);
            right = controller->GetCmdPressed(0x32, filter);
        } else {
            up = controller->GetCmdPressed(1, filter);
            down = controller->GetCmdPressed(2, filter);
            left = controller->GetCmdPressed(3, filter);
            right = controller->GetCmdPressed(4, filter);
        }
        goUp = 0;
        goDown = 0;
        goLeft = 0;
        goRight = 0;
        if (up && right) {
            goUp = 1;
            goRight = 1;
        } else if (up && left) {
            goUp = 1;
            goLeft = 1;
        } else if (down && right) {
            goDown = 1;
            goRight = 1;
        } else if (down && left) {
            goDown = 1;
            goLeft = 1;
        } else if (up) {
            goUp = 1;
        } else if (down) {
            goDown = 1;
        } else if (right) {
            goRight = 1;
        } else if (left) {
            goLeft = 1;
        }
        if (goUp)
            AptAddToInputQueue(AptInputType_Up, AptInputState_Pressed, input);
        if (goDown)
            AptAddToInputQueue(AptInputType_Down, AptInputState_Pressed, input);
        if (goLeft)
            AptAddToInputQueue(AptInputType_Left, AptInputState_Pressed, input);
        if (goRight)
            AptAddToInputQueue(AptInputType_Right, AptInputState_Pressed, input);
        if (noAnalog) {
            up = controller->GetCmdDown(0x2F, filter);
            down = controller->GetCmdDown(0x30, filter);
            left = controller->GetCmdDown(0x31, filter);
            right = controller->GetCmdDown(0x32, filter);
        } else {
            up = controller->GetCmdDown(1, filter);
            down = controller->GetCmdDown(2, filter);
            left = controller->GetCmdDown(3, filter);
            right = controller->GetCmdDown(4, filter);
        }
        goUp = 0;
        goDown = 0;
        goLeft = 0;
        goRight = 0;
        if (up && right) {
            goUp = 1;
            goRight = 1;
        } else if (up && left) {
            goUp = 1;
            goLeft = 1;
        } else if (down && right) {
            goDown = 1;
            goRight = 1;
        } else if (down && left) {
            goDown = 1;
            goLeft = 1;
        } else if (up) {
            goUp = 1;
        } else if (down) {
            goDown = 1;
        } else if (right) {
            goRight = 1;
        } else if (left) {
            goLeft = 1;
        }
        if (!up)
            RepeatClear(0);
        if (!down)
            RepeatClear(1);
        if (!left)
            RepeatClear(2);
        if (!right)
            RepeatClear(3);
        if (goUp && RepeatCheck(0))
            AptAddToInputQueue(AptInputType_Up, AptInputState_Pressed, input);
        if (goDown && RepeatCheck(1))
            AptAddToInputQueue(AptInputType_Down, AptInputState_Pressed, input);
        if (goLeft && RepeatCheck(2))
            AptAddToInputQueue(AptInputType_Left, AptInputState_Pressed, input);
        if (goRight && RepeatCheck(3))
            AptAddToInputQueue(AptInputType_Right, AptInputState_Pressed, input);
    } else {
        RepeatClear(0);
        RepeatClear(1);
        RepeatClear(2);
        RepeatClear(3);
    }
    if (controller->GetCmdPressed(8, filter))
        AptAddToInputQueue((AptInputType)0x12C, AptInputState_Pressed, input);
    if (controller->GetCmdPressed(7, filter))
        AptAddToInputQueue((AptInputType)0x12D, AptInputState_Pressed, input);
    if (controller->GetCmdPressed(5, filter))
        AptAddToInputQueue((AptInputType)'x', AptInputState_Pressed, input);
    if (controller->GetCmdPressed(6, filter))
        AptAddToInputQueue((AptInputType)'t', AptInputState_Pressed, input);
    if (controller->GetCmdPressed(0xB, filter))
        AptAddToInputQueue((AptInputType)0x132, AptInputState_Pressed, input);
    if (controller->GetCmdPressed(0xC, filter))
        AptAddToInputQueue((AptInputType)0x133, AptInputState_Pressed, input);
    if (controller->GetCmdPressed(0xD, filter))
        AptAddToInputQueue((AptInputType)0x134, AptInputState_Pressed, input);
    if (controller->GetCmdPressed(0xE, filter))
        AptAddToInputQueue((AptInputType)0x135, AptInputState_Pressed, input);
    if (controller->GetCmdPressed(9, filter))
        AptAddToInputQueue((AptInputType)'c', AptInputState_Pressed, input);
    if (controller->GetCmdPressed(0xA, filter)) {
        AptAddToInputQueue((AptInputType)'o', AptInputState_Pressed, input);
    } else if (controller->GetCmdDown(0xA, filter)) {
        if (blocked)
            AptAddToInputQueue((AptInputType)'u', AptInputState_Pressed, input);
    }
    if (controller->GetCmdPressed(0x10, filter))
        AptAddToInputQueue((AptInputType)'s', AptInputState_Pressed, input);
    return 0;
}

#ifdef NON_MATCHING
extern EMat4 vertexMatrix; // 0x511A50  AptAux.cpp's three
extern ERC *gPrc;          // 0x525C48
extern int iUseStencil;    // 0x49A71C
void AptGetAnimationSize(int *width, int *height); // 0x3617E8
void AptRender();                                  // 0x362F58

// The movie, between what the UI draws before and after it. The first time, once the movie's size
// is known, the window is set to look straight at it.
// Aligned, 229 of the 237 words match; by position 80 differ. On the wide screen's branch the game
// makes the top edge's zero anew after the two ratios, where ours has it in a register from before,
// and the instructions round it move with it. Tried: the edges cleared in either order, in each branch,
// in one statement or as literals in the fields' stores, a separate zero for the call declared in eight
// places, an array of edges, and a do and while round the ratios (96).
void AptViewer::Draw(ERC *rc)
{
    if (mLoaded) {
        mMutex.Acquire(0xFFFFFFFF);
        UIDrawTable::Instance()->ExecuteDrawsPreFlash(rc);
        gPrc = rc; // Wii: AptAuxPCEorGL_SetRC
        int movieWidth, movieHeight;
        AptGetAnimationSize(&movieWidth, &movieHeight);
        if (movieWidth && movieHeight && !field_0x354) {
            int width = movieWidth;
            int height = movieHeight;
            int left = 0;
            int top = 0;
            if (_pGfx->GetActualScreenXSize() > 640) {
                _pGfx->GetActualScreenYSize();
                left = 0;
                width = _pGfx->GetActualScreenXSize();
                height = _pGfx->GetActualScreenYSize();
            }
            field_0x40c = height;
            field_0x408 = top;
            field_0x400 = left;
            field_0x404 = width;
            if (movieWidth < _pGfx->GetActualScreenXSize()) {
                f32 ratioY = (f32)_pGfx->GetActualScreenYSize() / (f32)movieHeight;
                f32 ratioX = (f32)_pGfx->GetActualScreenXSize() / (f32)movieWidth;
                mWindow.SetOrthoProjectionForUIHD(left, width, height, top, 1.0f, 1000.0f, ratioX, ratioY, 1.0f, 1.0f,
                                                  1.0f);
            } else {
                mWindow.SetOrthoProjection(left, width, height, top, 1.0f, 1000.0f);
            }
            mWindow.SetLookAt(EVec3(0.0f, 0.0f, 35.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 1.0f, 0.0f));
            field_0x354 = 1;
        }
        mWindow.Select(rc);
        iUseStencil = 0;
        rc->StencilClear(0.0f, 0.0f, 1.0f, 1.0f, 0);
        vertexMatrix.Id();
        rc->DisableGeometryModes(6);
        AptRender();
        UIDrawTable::Instance()->ExecuteDrawsPostFlash(rc);
        mMutex.Release();
    }
}
#endif
