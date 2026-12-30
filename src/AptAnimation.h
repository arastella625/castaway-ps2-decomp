#ifndef APTANIMATION_H
#define APTANIMATION_H

#pragma interface

#include "AptCharacterInst.h"
#include "AptValuePtrStack.h"
#include "AptValueSet.h"

void *AptNonGCAllocSaveSize(unsigned int size); // 0x363998
void AptNonGCFreeSavedSize(void *block);        // 0x3639D0

extern unsigned int gNullInput; // no key press

// Wii: AptActionBlock, a frame's or an event's actions.
struct AptActionBlock {
    const unsigned char *mStream; // 0x0
};

// Wii: AptActionQueueC (AptAnimation.cpp), the actions and script functions waiting to run, in
// a ring of fixed size: the next to run at mFirst, the next free entry at mLast.
class AptActionQueueC {
public:
    // Wii: AptActionPool, one entry.
    struct AptActionPool {
        int mType;           // 0x00: 0 free, 1 an action block, 2 a function
        unsigned int mInput; // 0x04: the key press that caused it, for the Key methods
        union {
            struct {
                int mFrame;              // 0x08: a sprite's (0x28); a negative one has to be current
                AptActionBlock *mBlock;  // 0x0C
                AptCIH *mCIH;            // 0x10, counted
            } mAction;
            struct {
                AptCIH *mContext;        // 0x08, counted
                AptValue *mFunction;     // 0x0C, counted
                int mArgumentCount;      // 0x10
            } mCall;
        };

        static void *operator new[](unsigned int size) { return AptNonGCAllocSaveSize(size); }
        static void operator delete[](void *block) { AptNonGCFreeSavedSize(block); }
    };

    AptActionPool *mPool;    // 0x00
    AptActionPool *mFirst;   // 0x04
    AptActionPool *mLast;    // 0x08
    AptActionPool *mCurrent; // 0x0C: the one runActions is at
    int mSize;               // 0x10

    AptActionQueueC(unsigned int size)
    {
        mSize = size;
        mFirst = mLast = mPool = new AptActionPool[mSize];
        ClearActions();
    }
    ~AptActionQueueC()
    {
        delete[] mPool;
    }

    void ClearActions(); // 0x37E600
    void AddActionBack(AptActionBlock *block, AptCIH *cih, unsigned int input = gNullInput);  // 0x37E730
    void AddActionFront(AptActionBlock *block, AptCIH *cih, unsigned int input = gNullInput); // 0x37E7F8
    void AddFunctionBack(AptCIH *context, AptValue *function, int count, unsigned int input);  // 0x37E8B8
    void AddFunctionFront(AptCIH *context, AptValue *function, int count, unsigned int input); // 0x37E9C8
    void RemoveActionFor(AptCIH *cih);        // 0x37EAD0
    int GetDequeSize() const;                 // 0x37ECB0
    AptActionPool *GetDequeLocation(int index) const; // 0x37ECF0
    void RegisterReferences();                // 0x37ED48
    AptActionPool *GetNextItem(AptActionPool *item); // 0x37EF58

    AptActionPool *GetFirstItem() { return mFirst; }
    AptActionPool *GetCurItem() { return mCurrent; }
    void SetCurItem(AptActionPool *item) { mCurrent = item; }
    int IsLastItem(AptActionPool *item) { return item == mLast; }
    bool IsLastItemOrBeyond(AptActionPool *item)
    {
        if (mFirst <= mLast)
            return item >= mLast;
        return item >= mLast && item < mFirst;
    }
    AptActionPool *IncrementDequeLocation(AptActionPool *item)
    {
        AptActionPool *next = item + 1;
        if (next == mPool + mSize)
            next = mPool;
        return next;
    }
    AptActionPool *DecrementDequeLocation(AptActionPool *item)
    {
        AptActionPool *previous = item - 1;
        if (previous < mPool)
            previous = mPool + (mSize - 1);
        return previous;
    }

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x37EF28
};

// Wii: AptIntervalTimer, what setInterval starts.
class AptIntervalTimer {
public:
    int mId;              // 0x00: 0 when free
    AptValue *mFunction;  // 0x04, counted
    float mInterval;      // 0x08: milliseconds
    float mRemaining;     // 0x0C: until the next call
    AptValue *mThis;      // 0x10: the undefined value for the function's own clip
    AptValuePtrStack<AptValue> mParams; // 0x14

    AptIntervalTimer() : mId(0), mFunction(0), mInterval(0.0f), mRemaining(0.0f), mParams(6) {}
    // Before cleanParams, so it calls the out-of-line copy.
    ~AptIntervalTimer() { cleanParams(); }

#ifdef APTANIMATION_DEFINES_INLINES
    void cleanParams();
#else
    void cleanParams() // 0x37EE48
    {
        int count = mParams.size();
        for (int i = 0; i < count; i++)
            mParams.pop();
    }
#endif

    static void *operator new[](unsigned int size) { return AptNonGCAllocSaveSize(size); }
    static void operator delete[](void *block) { AptNonGCFreeSavedSize(block); }
};

// Wii: ButtonHitTestRecord, a button drawn this frame and where.
struct ButtonHitTestRecord {
    AptCIH *mButton;   // 0x00, counted
    AptMatrix mMatrix; // 0x04

    static void *operator new[](unsigned int size) { return AptNonGCAllocSaveSize(size); }
    static void operator delete[](void *block) { AptNonGCFreeSavedSize(block); }
};

// Wii: AptInitParmsT, the sizes the game gives AptInitialize. The constructor has the defaults.
struct AptInitParmsT {
    int mButtonSetSize;     // 0x00
    int mInputSetSize;      // 0x04
    int mKeyListenerCount;  // 0x08
    int mActionQueueSize;   // 0x0C
    int mMaxIntervalTimers; // 0x10
    int mMaxButtons;        // 0x14
    int mMaxNewInsts;       // 0x18
    int mMaxInputs;         // 0x1C
    int mStackSize;         // 0x20: the interpreter's operand stack
    int mObjectStackSize;   // 0x24: and its three others
    int mValuesToRelease;   // 0x28: gpValuesToRelease's size
    int mStringPoolSize;    // 0x2C
    int mRegisterBlockSize; // 0x30
    int mMaxZombies;        // 0x34: gpZombieVector's size, 0 for no vector
    bool field_0x38;        // 0x38
    bool mPrintZombieReferences; // 0x3C

    AptInitParmsT()
        : mButtonSetSize(0x200), mInputSetSize(0x200), mKeyListenerCount(0x40), mActionQueueSize(0x100),
          mMaxIntervalTimers(0x40), mMaxButtons(0x100), mMaxNewInsts(0x180), mMaxInputs(0x40),
          mStackSize(0x180), mObjectStackSize(0x20), mValuesToRelease(0x100), mStringPoolSize(0x400),
          mRegisterBlockSize(0x80), mMaxZombies(0x40), field_0x38(false), mPrintZombieReferences(false)
    {
    }
};

// Wii: AptInputType, AptInputState and AptInputController, the parts of one input event.
// The types move the focus between the menu's buttons (AptInput.cpp).
enum AptInputType {
    AptInputType_Left = 1,
    AptInputType_Right = 2,
    AptInputType_Up = 14,
    AptInputType_Down = 15,
    AptInputType_Last = 0x1000 // name and value ours: the game passes types up to 0x135
};
enum AptInputState { AptInputState_Pressed, AptInputState_Released };
enum AptInputController { AptInputController_Unnamed };

// Wii: AptAnimationPoolData (gpPool), the running movie: its root display list, its input
// queue, its timers and the actions waiting to run. The names RegisterReferences passes are
// in quotes.
class AptAnimationPoolData {
public:
    // The instances placed while the frame runs, each counted (AddToDisplayList).
    AptCIH **mPlaced;                      // 0x00: "apNewInsts"
    int mPlacedCount;                      // 0x04
    AptValueSet<AptCIH *> mButtonSet;      // 0x08
    int mButtonCount;                      // 0x10
    ButtonHitTestRecord *mButtons;         // 0x14: "aButtonInstanceList"
    AptValueSet<AptValue *> mKeyListeners; // 0x18: what Key.addListener adds
    AptValueSet<AptCIH *> mInputSet;       // 0x20
    AptDisplayList mDisplayList;           // 0x28: _AptInternalRender renders it
    AptIntervalTimer *mTimers;             // 0x2C: "aIntervalTimers"
    int mTimerCount;                       // 0x30
    int mInputCount;                       // 0x34: AptFlushInputQueue clears it
    unsigned int *mInputs;                 // 0x38: AptInputEvent's packed words
    // What startDrag set up (_FunctionAptActionStartDragMovie): the clip that follows the
    // mouse, the corners it stays within (-9999 for no limit) and how far from its origin the
    // mouse took it.
    AptValue *mDragged;          // 0x3C, counted
    AptRect mDragLimits;         // 0x40
    float mDragOffsetX;          // 0x50
    float mDragOffsetY;          // 0x54
    AptValue *field_0x58;        // 0x58
    AptValue *field_0x5C;        // 0x5C
    AptValue *field_0x60;        // 0x60
    AptCIH *mFocusButton;        // 0x64: "pFocusButton"
    int field_0x68;              // 0x68
    int mMouseX;                 // 0x6C
    int mMouseY;                 // 0x70
    // The two analog sticks (AptKey::sMethod_getAnalogStickInfo).
    float mLeftStickX;           // 0x74
    float mLeftStickY;           // 0x78
    u8 pad_0x7c[0x8];
    float mRightStickX;          // 0x84
    float mRightStickY;          // 0x88
    u8 pad_0x8c[0x8];
    AptCIH *mInputMask;          // 0x94: "pInputMask": only it and what is in it get input
    AptActionQueueC *mActionQueue; // 0x98
    int mMaxNewInsts;            // 0x9C
    int mMaxIntervalTimers;      // 0xA0
    int mMaxInputs;              // 0xA4
    int mMaxButtons;             // 0xA8

    AptAnimationPoolData(const AptInitParmsT &parms); // 0x37C7C0
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    ~AptAnimationPoolData();    // 0x37CA18
    void PreDestroy();          // 0x37CD10
    void tickIntervalTimers(int milliseconds); // 0x37D030
    void _tickNewInsts();       // 0x37D420
    void runActions();          // 0x37D5A0
    void addInput(unsigned int input); // 0x37D900
    void addInput(AptInputType type, AptInputState state, AptInputController controller); // 0x37D990
    void removeTimerFunctions(AptCIH *cih); // 0x37D9C8
    void clearBIL();            // 0x37DB98: the button instance list
    void appendButtonToBIL(AptCIH *cih, AptMatrix *matrix); // 0x37DC40
    void removeFromBIL(AptCIH *cih); // 0x37DD08
    int isInputMasked(AptCIH *cih);  // 0x37DE08
    void RegisterReferences();  // 0x37E300
    // In AptInput.cpp.
    void _doButtonActions(AptCIH *button, int conditions); // 0x3962F8
    void setValidFocusButton(); // 0x396528
    void ProcessInputSet(AptInputType type, AptInputState state, unsigned int input,
                         AptInputController controller, bool first); // 0x3966F0
    void ProcessListenerEvents(AptInputType type, AptInputState state, unsigned int input,
                               AptInputController controller); // 0x3969D0
    void AddListenerToQueue(AptValue *listener, int event, unsigned int input); // 0x396AC8
    bool HandleFocusButton(AptInputType type, AptInputState state, AptCIH **target); // 0x396D60
    void HandleAutoNav(AptCIH *target, AptInputType type, AptInputState state); // 0x397278
    void ProcessAptInput(unsigned int input, bool first); // 0x397420
    void ProcessInputs();       // 0x3974E0

    int GetMaxIntervalTimers() { return mMaxIntervalTimers; }
#if defined(APTANIMATION_DEFINES_INLINES) || defined(APTANIMATION_DEFER_INLINES)
    AptActionQueueC *GetActionPool();
#else
    AptActionQueueC *GetActionPool() { return mActionQueue; } // 0x38D358
#endif
    void addActionBack(AptActionBlock *block, AptCIH *cih, unsigned int input = gNullInput)
    {
        GetActionPool()->AddActionBack(block, cih, input);
    }
    void addActionFront(AptActionBlock *block, AptCIH *cih, unsigned int input)
    {
        GetActionPool()->AddActionFront(block, cih, input);
    }
    void addFunctionBack(AptCIH *context, AptValue *function, int count, unsigned int input)
    {
        GetActionPool()->AddFunctionBack(context, function, count, input);
    }
    void addFunctionFront(AptCIH *context, AptValue *function, int count, unsigned int input)
    {
        GetActionPool()->AddFunctionFront(context, function, count, input);
    }

    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }
};
extern AptAnimationPoolData *gpPool;           // 0x529938

#endif
