#ifndef GAME_APTVIEWER_H
#define GAME_APTVIEWER_H

#include "common/types.h"
#include "game/simulator/core/Lot.h"
#include "engine/graphics/E3DWindow.h"
#include "base/core/EThreadMutex.h"
#include "base/core/engine/dependencies/EAHeap.h"

class EController;
class EClock; // engine/core/EClockMan.h, which SoundPlayer.h users cannot include
class UIObjectBase;

// Wii: AptViewer, the Flash (Apt) player (game/unity on Wii) the UI targets drive;
// _globals.mAptViewer is the one instance. Only what the UI code calls is declared, with Wii's
// names. game/simulator/core2/cSimulator.cpp has its own view of the class from before this
// header.
void StartItAll(); // 0x3063D0

class AptViewer {
public:
    // A member, not a base: the constructor stores no vtable of AptViewer's on either build.
    E3DWindow mWindow;           // 0x000  name ours
    int mLoaded;                 // 0x350  Wii +0x358, a byte; UnLoad clears it. Name ours
    int field_0x354;             // 0x354  Wii +0x359, a byte
    EMutex mMutex;               // 0x358  Wii +0x35C; name ours
    EClock *mClock;              // 0x370  Wii +0x378: new EClock, started at construction
    f32 field_0x374;             // 0x374  Wii +0x37C, a float set to 0
    f32 field_0x378;             // 0x378  Wii +0x380
    char mFile[0x20];            // 0x37C  the movie Load started
    int field_0x39c;             // 0x39c
    int mAllowControllerReading; // 0x3a0  AllowControllerReading stores it
    int mUseButtonFilters;       // 0x3a4  Wii: a byte at +0x3A4, // SetUseButtonFilters
    int mController;             // 0x3a8  passed to OnePlayerReadController; -1 is none
    // Wii: aptFilterStackEntry, whose constructor clears both words.
    struct ButtonFilter {
        u32 mId;
        const char *mName;
        ButtonFilter() : mId(0), mName(0) {}
    } mButtonFilters[10];        // 0x3ac
    int mButtonFilter;           // 0x3fc  the one on top
    int field_0x400;             // 0x400  the four words the constructor clears last
    int field_0x404;             // 0x404
    int field_0x408;             // 0x408
    int field_0x40c;             // 0x40c

    static f32 repeatSeconds; // 0x49A760: how long since the last update ended, Wii's name

    static int repeatRate[4];  // 0x49A768  Wii's names, these two
    static int repeatCount[4]; // 0x49A778

    AptViewer(); // 0x344A08
    ~AptViewer(); // 0x3064A0
    static void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    static void operator delete(void *viewer) { MainHeap()->Free(viewer); }

    // Wii's names.
    // Wii: a function; inlined on PS2 (EGlobal::LoadIntroRequirements).
    void Init()
    {
        if (!field_0x39c) {
            StartItAll();
            field_0x39c = true;
        } else {
            field_0x39c = true;
        }
        mButtonFilter = 0;
    }
    void UnLoad();                                           // 0x344C08
    // Plays a movie; wait: until it says it is ready.
    void Load(const char *file, bool wait);                  // 0x306BD8
    int NewReadController(int a, bool b, int c, bool d);     // 0x344C78
    void UpdateAll();                                        // 0x306690  Wii's name
    void Draw(class ERC *rc);                                // 0x306820  Wii's name
    int OnePlayerReadController(int player, int pad);   // 0x306DF8
    u32 GetCurrentAptButtonFilter() const;                   // 0x344E98
    // Wii's names: whether a held direction (up, down, left, right) repeats now. The frame time it
    // adds up is a function's own static.
    bool RepeatCheck(int direction) const;                   // 0x306D10
    void RepeatClear(int direction) const
    {
        repeatCount[direction] = 0;
        repeatRate[direction] = 22;
    }

    // Wii: a function; inlined on PS2 (customControlRender).
    const EMat4 &GetNormalizedProjection() const { return mWindow.mUnitProjection; }

    // Wii: a function; inlined on PS2 as a word store (LiveModeInitState::Reset).
    void SetUseButtonFilters(bool use) { mUseButtonFilters = use; }

    // Puts the object first in the list of those the movies talk to.
    UIObjectBase *NewSetMessageHandler(UIObjectBase *object) const; // 0x344F68
    int NewRemoveMessageHandler(UIObjectBase *object) const; // 0x344FF8
    EController *GetPlayersController() const; // 0x344EC8
    // Stores the flag at +0x3A0 and returns the old one.
    int AllowControllerReading(bool allow); // 0x345080
    // The argument list must be `const char *const *`: CURTarget::UpdateFlashWithPosition builds
    // it as a `const char *const []`, which g++ copies twice on the stack.
    void NewCallFunction2(const char *a, char *b, const char *c, int d,
                          const char *const *e) const; // 0x344AE0
    // Calls the ActionScript function name with count string arguments after count; UIReflow
    // passes the method name and the command. void: the callers reuse v0 straight after it
    // (MODTarget::ShowMood, TIRTarget::TransitionIn).
    void NewCallFunction(const char *name, char *result, const char *target, int count, ...); // 0x306610
    // The old form of NewCallFunction: on both builds an empty body that only spills the
    // variable arguments (WrapperPaneBase still calls it).
    void CallFunction(char *name, char *result, char *target, int count, ...) const; // 0x3065E8
    // A button filter limits which controller commands reach Flash. Push returns its id or 0.
    u32 PushAptButtonFilter(const char *name);                // 0x344D18
    void PopAptButtonFilter(u32 id);                          // 0x3078A8
    void AddCmdToAptButtonFilter(u32 id, ECTRL_CMD cmd);      // 0x344DD8
    void RemoveCmdFromAptButtonFilter(u32 id, ECTRL_CMD cmd); // 0x344E38
};

// Wii: gAptOptFlags, Apt's option bits; a doubleword on PS2. The constructor sets bit 1.
extern unsigned long gAptOptFlags; // 0x49DF80  long is 64 bits on the EE

// Wii: _gpAptViewer, the same viewer as _globals.mAptViewer; UIReflow reads this one.
extern AptViewer *_gpAptViewer; // 0x52570C

// Wii: SimsAptMalloc__FUl (game/unity), memory for strings a UI target hands to Flash. The size is a
// size_t: unsigned long on Wii, but a 32-bit unsigned int here, where long is 64 bits (a size
// computed with sizeof is not zero-extended in FCMTarget::GetLocalizable, and
// MMUTarget::GetLotListItemName passes (length + 1) << 1 with no widening).
FPHeap *AptHeap(); // 0x3BF960
void *SimsAptMalloc(unsigned int size); // 0x344028
void SimsAptFreeFunc(void *memory);      // 0x344060
// Wii: UTF8ToUCS2, length bytes of text into 16-bit characters at out.
void UTF8ToUCS2(char *text, int length, u16 *out); // 0x3444A8
// Wii: UCS2ToUTF8__FPUsiPc, the reverse: length 16-bit characters into UTF-8 at out. The
// return type is a guess.
void UCS2ToUTF8(u16 *text, int length, char *out); // 0x302AF0

// Wii: bAptAuxAsyncFlashLoadQueueEmpty and its getter: set while no Flash movie is waiting to
// load (a word on PS2).
extern bool bAptAuxAsyncFlashLoadQueueEmpty; // 0x49A704
bool GetAptAuxAsyncFlashLoadQueueEmpty();     // 0x344010

// Wii's name: starts Apt.

class AptValue;
// Wii: loadVariables__FPCc and loadVariablesNULL__Fv, Flash's loadVariables callbacks. Both
// return a fixed string value; loadVariables ignores its argument.
AptValue *loadVariables(const char *url); // 0x3440A0
AptValue *loadVariablesNULL();            // 0x3440C0

#endif
