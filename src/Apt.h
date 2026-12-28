#ifndef APT_H
#define APT_H

// Free functions of Apt.cpp. Only what callers use is declared.

#include "AptAnimation.h"
#include "AptXml.h"
#include "AptValueSet.h"
#include "AptCIH.h"
#include "AptMiscObjects.h"
#include "AptScriptColour.h"
#include "AptStringVector.h"

// Wii: walks gpZombieVector and frees the clips whose zombie count reached zero.
void AptUpdateZombieVector(bool force); // 0x3636E0

// Wii: AptSavedInputRecord, one entry of the input recorder: the tick and what happened.
struct AptSavedInputRecord {
    int mTick; // 0x0
    int mType; // 0x4: 3 is a screen grab; otherwise the packed input
};

// What mLoadString is given: the text and how to lay it out. It writes the box it took back.
// The names are ours, from the text field's.
struct AptStringParms {
    const char *mFont;       // 0x00
    float mX1;               // 0x04
    float mY1;               // 0x08
    float mX2;               // 0x0C
    float mY2;               // 0x10
    int mAlign;              // 0x14
    int mAutoSize;           // 0x18
    int mMaxScroll;          // 0x1C: written back
    float field_0x20;        // 0x20: written back
    int field_0x24;          // 0x24: the definition's field_0x24
    int field_0x28;          // 0x28: the definition's field_0x28
    unsigned int mColour;    // 0x2C
    unsigned int mBackgroundColour; // 0x30
    unsigned int mBorderColour;     // 0x34
    int mBackground;         // 0x38
    int mBorder;             // 0x3C
    float field_0x40;        // 0x40: written back
    float field_0x44;        // 0x44: written back
    float mFontSize;         // 0x48
    int mScroll;             // 0x4C
    u8 pad_0x50[0x4];
    const char *mText;       // 0x54
    unsigned int mFlags;     // 0x58
    void *mString;           // 0x5C: the one made before
    unsigned int mStyle;     // 0x60: TextFormat's
    int field_0x64;          // 0x64: TextFormat's field_0x14 to field_0x1C
    int field_0x68;          // 0x68
    int field_0x6C;          // 0x6C
};

// Wii: AptUserFunctions (0xAC bytes on the Wii), the callbacks the game hands Apt. Only the
// slots the PS2 code calls are named; the names are ours, from the Wii caller.
struct AptUserFunctions {
    void *(*mMemAlloc)(unsigned int size);                       // 0x00
    void (*mMemFree)(void *block);                               // 0x04
    void (*mMemFreeSize)(void *block, unsigned int size);        // 0x08
    void *mUnknownC;                                             // 0x0C
    void (*mSetBackgroundColour)(unsigned int colour);           // 0x10
    // Wii: where trace() output goes, printf-style (_FunctionAptActionTrace).
    void (*mTrace)(const char *format, ...);                     // 0x14
    void (*mSaveInput)(AptSavedInputRecord *record, int count);  // 0x18
    void (*mScreenGrab)(const char *name);                       // 0x1C
    // Loading: asks the game for a movie file, returns it, and says it has been resolved.
    void (*mLoadAnimation)(const char *name, AptSharedPtr<AptFile> file); // 0x20
    void (*mUnloadAnimation)(void *handle);                      // 0x24
    void (*mLoaded)(void *header);                               // 0x28
    void *mUnknown2C;                                            // 0x2C
    // Wii doFSCommand: the command after the "FSCommand:" prefix, and its argument.
    void (*mFSCommand)(const char *command, const char *args);   // 0x30
    // The game's name=value pairs for a url, and for none (loadVariables).
    AptValue *(*mLoadVariables)(const char *url);                // 0x34
    AptValue *(*mLoadVariablesNULL)();                           // 0x38
    // Sets a member of an extern object, by name, to a value's text (SetMember).
    void (*mSetExternMember)(const char *name, const char *value); // 0x3C
    // The value of a member of an extern object, by name (_FunctionAptActionGetMember).
    AptValue *(*mGetExternMember)(const char *name);             // 0x40
    void *mUnknown44;                                            // 0x44
    // The game lays out a text field's text and draws it: what it makes for one, and frees.
    void *(*mLoadString)(AptStringParms *parms);                 // 0x48
    void (*mUnloadString)(void *string, unsigned int flags);     // 0x4C
    void *mUnknown50;                                            // 0x50
    // The game's side of a movie's characters: made as the file is resolved, by the file's
    // handle and the character's index. A sound also gets the name it is exported under.
    void *(*mLoadSound)(void *handle, int character, const char *name); // 0x54
    void (*mUnloadSound)(void *sound);                           // 0x58
    // Starts a sound a movie exports, by its handle and name (AptSound::sMethod_start).
    void (*mStartSound)(void *sound, const char *name);          // 0x5C
    void *mUnknown60;                                            // 0x60
    void *(*mLoadBitmap)(void *handle, int character);           // 0x64
    void (*mUnloadBitmap)(void *bitmap);                         // 0x68
    void (*mLinkBitmap)(void *handle, int character, void *bitmap); // 0x6C: once the imports are in
    void *(*mLoadShape)(void *handle, int character);            // 0x70
    void (*mUnloadShape)(void *shape);                           // 0x74
    // The transforms what is drawn next goes through (AptRenderingContext).
    void (*mSetVertexMatrix)(const AptMatrix *matrix);           // 0x78
    void (*mSetColourTransform)(const AptCXForm *cxform);        // 0x7C
    void (*mDrawShape)(void *shape, AptMaskRenderOperation operation); // 0x80
    void *mUnknown84[2];                                         // 0x84
    // Whether a point is on a clip's shape, not just in its box (hitTest).
    int (*mHitTestShape)(AptValue *clip, float x, float y);      // 0x8C
    void *mUnknown90;                                            // 0x90
    // How much of a file has loaded; LoadVars passes no name and 3.
    int (*mGetBytesTotal)(const char *file, int type);                   // 0x94
    int (*mGetBytesLoaded)(const char *file, int type);                  // 0x98
    // Told the name of a variable that is not found (getVariable).
    void (*mVariableNotFound)(const char *name);                 // 0x9C
};

extern AptUserFunctions gAptFuncs;  // 0x529820

// Wii: functions of their own in Apt.cpp; inlined on PS2.
inline void *AptValueGC_PoolManager::operator new(unsigned int size)
{
    return gAptFuncs.mMemAlloc(size);
}
inline void AptValueGC_PoolManager::operator delete(void *block, unsigned int size)
{
    gAptFuncs.mMemFreeSize(block, size);
}
inline AptValueGC_PoolManager::AptValueGC_PoolManager(unsigned int firstPoolSize, unsigned int poolSize)
    : DOGMA_PoolManager(firstPoolSize, poolSize, snMinAllocation, snMaxAllocation, snOffsetToStoreNext, true,
                        snOffsetToStoreSize, false, snOffsetToStorePrev, true)
{
}
inline AptValueGC_PoolManager::~AptValueGC_PoolManager()
{
}

extern int gnCurTick;               // 0x529934
extern int gbSavedInputsEnabled;    // 0x49DF6C

void _addScreenGrabToSavedInputs(); // 0x3619D0

// Wii: gSIPlayback, the saved inputs being played back (AptDebugPlaySavedInputs). While
// mRecords is set, live input is not queued.
struct AptSIPlayback {
    AptSavedInputRecord *mRecords; // 0x00
    AptSavedInputRecord *mNext;    // 0x04
    int mCount;                    // 0x08
    int field_0xC;                 // 0x0C
    int mIndex;                    // 0x10
};
extern AptSIPlayback gSIPlayback; // 0x529920

// Wii: IAptXmlImpl, the game's XML parser behind Apt's XML object.
class IAptXmlImpl {
public:
    virtual IAptXml *createNewAptXml(const char *text) = 0;
};
extern IAptXmlImpl *gpAptXmlImpl; // 0x49DF90

extern int bInitialized;                       // 0x52994C
extern AptNativeHash *gpObjRegistrationHash;   // 0x52AC04
// The size of a value of each type, indexed by its vtable index.
extern const unsigned char AptValueSizesByVType[]; // 0x4DDE90

// Wii: AptExtObject (type 0x25), a value the game defines; it carries its own size.
class AptExtObject {
public:
    u8 pad_0x0[0x10];
    int mSize; // 0x10

    int GetSize() const { return mSize; }
};

// Wii: AptMath, the clip rectangle stack. ClipStackPop is inlined on PS2; the pointer it returns
// is never used there, so only the count is touched.
class AptMath {
public:
    // One entry: a whole matrix and colour transform.
    struct ClipEntry {
        struct Colour {
            float mChannels[4];
        };
        float mMatrix[16]; // 0x00
        Colour mMul;       // 0x40
        Colour mAdd;       // 0x50
    };

    static void ClipStackMakeUnit();             // 0x39AC58
    static void ClipStackInit(unsigned int size); // 0x39AD70
    static void ClipStackShutdown();             // 0x39AE28
    static void ClipStackPushUnit(); // 0x39AD48
    static unsigned short m_nStackCount; // 0x49E81A
    static ClipEntry *m_pStackBase;       // 0x49E810
    static u8 *m_pAllocatedBase;          // 0x49E814
    static unsigned short m_nStackCapacity; // 0x49E818
    static ClipEntry *ClipStackGetTop() { return &m_pStackBase[m_nStackCount]; }
    static ClipEntry *ClipStackPush()
    {
        m_nStackCount++;
        return &m_pStackBase[m_nStackCount];
    }
    // Wii: a clip's matrix as four rows of four.
    static void MatConvert(ClipEntry *entry, const AptMatrix *matrix)
    {
        entry->mMatrix[0] = matrix->a;
        entry->mMatrix[1] = matrix->b;
        entry->mMatrix[2] = 0.0f;
        entry->mMatrix[3] = 0.0f;
        entry->mMatrix[4] = matrix->c;
        entry->mMatrix[5] = matrix->d;
        entry->mMatrix[6] = 0.0f;
        entry->mMatrix[7] = 0.0f;
        entry->mMatrix[8] = 0.0f;
        entry->mMatrix[9] = 0.0f;
        entry->mMatrix[10] = 1.0f;
        entry->mMatrix[11] = 0.0f;
        entry->mMatrix[12] = matrix->tx;
        entry->mMatrix[13] = matrix->ty;
        entry->mMatrix[14] = 0.0f;
        entry->mMatrix[15] = 1.0f;
    }
    // The parent's entry goes to vf4 to vf7, vf19 and vf20, and the child's becomes the product.
    // Names ours.
    static void ClipLoad(ClipEntry *entry)
    {
        __asm__ __volatile__("lqc2 $vf4,0(%0)\n\tlqc2 $vf5,16(%0)\n\tlqc2 $vf6,32(%0)\n\t"
                             "lqc2 $vf7,48(%0)\n\tlqc2 $vf19,64(%0)\n\tlqc2 $vf20,80(%0)"
                             : : "r"(entry));
    }
    static void ClipConcat(ClipEntry *entry)
    {
        __asm__ __volatile__(
            "lqc2 $vf8,0(%1)\n\tvmul.xyzw $vf19,$vf19,$vf8\n\tlqc2 $vf8,0(%0)\n\t"
            "vadd.xyzw $vf20,$vf20,$vf8\n\tlqc2 $vf8,0(%2)\n\tlqc2 $vf9,16(%2)\n\t"
            "lqc2 $vf11,48(%2)\n\tvmulax.xyzw ACC,$vf4,$vf8x\n\tvmaddy.xyzw $vf8,$vf5,$vf8y\n\t"
            "vmulax.xyzw ACC,$vf4,$vf9x\n\tsqc2 $vf19,64(%2)\n\tvmaddy.xyzw $vf9,$vf5,$vf9y\n\t"
            "vmulax.xyzw ACC,$vf4,$vf11x\n\tsqc2 $vf20,80(%2)\n\t"
            "vmadday.xyzw ACC,$vf5,$vf11y\n\tvmaddw.xyzw $vf11,$vf7,$vf11w\n\t"
            "vmove.xyzw $vf4,$vf8\n\tvmove.xyzw $vf5,$vf9\n\tvmove.xy $vf7,$vf11\n\t"
            "sqc2 $vf4,0(%2)\n\tsqc2 $vf5,16(%2)\n\tsqc2 $vf6,32(%2)\n\tsqc2 $vf7,48(%2)"
            : : "r"(&entry->mAdd), "r"(&entry->mMul), "r"(entry) : "memory");
    }
    static void *ClipStackPop()
    {
        m_nStackCount--;
        return &m_pStackBase[m_nStackCount];
    }
};

// Wii: gAptOptFlags, Apt's option bits, a doubleword on PS2; bit 0 puts the stacks in the
// scratchpad (AptMath::ClipStackInit, AptFastStack).
extern unsigned long gAptOptFlags; // 0x49DF80  long is 64 bits on the EE
// Wii: whether a new text field scrolls with the mouse wheel.
extern bool bDefaultMouseWheel; // 0x49DF88

// Wii: AptFastStack, which moves the program's stack to the scratchpad while Apt runs. Its two
// functions are written in assembly.
class AptFastStack {
public:
    static void Begin(unsigned int words, unsigned int size); // 0x395940
    static void End();                                        // 0x3959C8
    static int IsActive() { return spSavedStack != 0; }

    static void *spSavedStack; // 0x50A74C, name ours
};

// Wii: AptFileSavedInputState, a file and whether it has loaded (the second field not read).
struct AptFileSavedInputState {
    EAStringC mName; // 0x0
    int field_0x4;   // 0x4
};

// Wii: AptSavedInputCheckpoints, which files the saved inputs wait for.
class AptSavedInputCheckpoints {
public:
    AptStringVector<AptFileSavedInputState> mFiles; // 0x0

    ~AptSavedInputCheckpoints(); // 0x363C60
    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }
};
extern AptSavedInputCheckpoints *gpSavedInputCheckpoints; // 0x529948

extern AptValueVector *gpZombieVector;  // 0x49DF78: clips that have ended but are still referred to
extern bool gbGarbageCollectThisFrame; // 0x49DF70
extern EAStringC gstrTempString;       // 0x5298D0
extern int gbBackgroundColorSet;       // 0x52993C

void AptValueShutdown(int force);  // 0x3AB2C8
void AptValueShutdownRemaining();  // 0x3AB768

void AptAllocatorInitialize(unsigned int a, unsigned int b, unsigned int c, unsigned int d); // 0x361388
void AptAllocatorShutdown();             // 0x361460
void AptShutdown(int force);             // 0x3611D8
void AptInitializeGC();                  // 0x361510
void AptSetValidFocusButton();           // 0x3618C8
void AptLoadAnimation(const char *movie, const char *target); // 0x3618F0
int _tick(unsigned int milliseconds);    // 0x361A50
void _playbackSavedInputs(unsigned int milliseconds); // 0x361C28
void _AptInternalUpdate(unsigned int milliseconds);   // 0x362C48
void AptUpdate(unsigned int milliseconds); // 0x362EF0
void AptRender();                        // 0x362F58
void AptPartialGarbageCollection();      // 0x3636B0
void AptSetSwfVersion(int version);      // 0x3636C0
void AptNonGCFreeSavedSize(void *block); // 0x3639D0
void CleanAllNativeFunctions();          // 0x361530
AptCIH *_AptGetAnimationAtLevel(int level); // 0x361640
void AptGetAnimationSize(int *width, int *height); // 0x3617E8
void _AptInternalRender();               // 0x362E88
void AptAddToInputQueue(AptInputType type, AptInputState state, AptInputController controller); // 0x362F78
void AptDebugPlaySavedInputs(AptSavedInputRecord *records, int count); // 0x363380
void AptSetXMLImplementor(IAptXmlImpl *impl); // 0x363660
void AptFlushInputQueue();               // 0x363678
void AptRegisterGlobalReferences();      // 0x363908
int AptGetSizeOfAptValue(const AptValue *value); // 0x363968
// Wii: the Flash version of the movie that is playing.
extern int nSwfVersion;   // 0x49DF94
int AptGetSwfVersion();   // 0x3636D0
float Apt_atoff(const char *text); // 0x3633A8
void *AptNonGCAllocSaveSize(unsigned int size);  // 0x363998: the size goes in the word before

#endif
