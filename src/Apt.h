#ifndef APT_H
#define APT_H

// Free functions of Apt.cpp. Only what callers use is declared.

#include "AptValueSet.h"
#include "AptCIH.h"
#include "AptMiscObjects.h"
#include "AptScriptColour.h"

// Wii: walks gpZombieVector and frees the clips whose zombie count reached zero.
void AptUpdateZombieVector(bool force); // 0x3636E0

// Wii: AptSavedInputRecord, one entry of the input recorder: the tick and what happened.
struct AptSavedInputRecord {
    int mTick; // 0x0
    int mType; // 0x4: 3 is a screen grab
};

// Wii: AptUserFunctions (0xAC bytes on the Wii), the callbacks the game hands Apt. Only the
// slots the PS2 code calls are named; the names are ours, from the Wii caller.
struct AptUserFunctions {
    void *(*mMemAlloc)(unsigned int size);                       // 0x00
    void (*mMemFree)(void *block);                               // 0x04
    void (*mMemFreeSize)(void *block, unsigned int size);        // 0x08
    void *mUnknownC[2];                                          // 0x0C
    // Wii: where trace() output goes, printf-style (_FunctionAptActionTrace).
    void (*mTrace)(const char *format, ...);                     // 0x14
    void (*mSaveInput)(AptSavedInputRecord *record, int count);  // 0x18
    void (*mScreenGrab)(const char *name);                       // 0x1C
    void *mUnknown20[4];                                         // 0x20
    // Wii doFSCommand: the command after the "FSCommand:" prefix, and its argument.
    void (*mFSCommand)(const char *command, const char *args);   // 0x30
    void *mUnknown34[2];                                         // 0x34
    // Sets a member of an extern object, by name, to a value's text (SetMember).
    void (*mSetExternMember)(const char *name, const char *value); // 0x3C
    // The value of a member of an extern object, by name (_FunctionAptActionGetMember).
    AptValue *(*mGetExternMember)(const char *name);             // 0x40
    void *mUnknown44[6];                                         // 0x44
    // Starts a sound a movie exports, by its handle and name (AptSound::sMethod_start).
    void (*mStartSound)(void *sound, const char *name);          // 0x5C
    void *mUnknown60[6];                                         // 0x60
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
class IAptXmlImpl;
extern IAptXmlImpl *gpAptXmlImpl; // 0x49DF90

// Wii: AptInputType, AptInputState and AptInputController, the parts of one input event.
enum AptInputType { AptInputType_Unnamed };
enum AptInputState { AptInputState_Unnamed };
enum AptInputController { AptInputController_Unnamed };

// Wii: AptAnimationPoolData (gpPool), the running movie: its root display list and the input
// queue. Only what Apt.cpp's callers use is declared.
class AptAnimationPoolData {
public:
    // The instances placed while the frame runs, each counted (AddToDisplayList).
    AptCIH **mPlaced;            // 0x00
    int mPlacedCount;            // 0x04
    u8 pad_0x8[0x10];
    AptValueSet<AptValue *> mKeyListeners; // 0x18: what Key.addListener adds
    u8 pad_0x20[0x8];
    AptDisplayList mDisplayList; // 0x28: _AptInternalRender renders it
    u8 pad_0x2c[0x8];
    int mInputCount;             // 0x34: AptFlushInputQueue clears it
    u8 pad_0x38[0x4];
    // What startDrag set up (_FunctionAptActionStartDragMovie): the clip that follows the
    // mouse, the corners it stays within (-9999 for no limit) and how far from its origin the
    // mouse took it.
    AptValue *mDragged;          // 0x3C, counted
    AptRect mDragLimits;         // 0x40
    float mDragOffsetX;          // 0x50
    float mDragOffsetY;          // 0x54
    u8 pad_0x58[0x14];
    int mMouseX;                 // 0x6C
    int mMouseY;                 // 0x70
    // The two analog sticks (AptKey::sMethod_getAnalogStickInfo).
    float mLeftStickX;           // 0x74
    float mLeftStickY;           // 0x78
    u8 pad_0x7c[0x8];
    float mRightStickX;          // 0x84
    float mRightStickY;          // 0x88

    void addInput(AptInputType type, AptInputState state, AptInputController controller); // 0x37D990
    void _tickNewInsts();       // 0x37D420
    void clearBIL();            // 0x37DB98
    void RegisterReferences();  // 0x37E300
};
extern AptAnimationPoolData *gpPool;           // 0x529938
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
    static void ClipStackPushUnit(); // 0x39AD48
    static unsigned short m_nStackCount; // 0x49E81A
    static u8 *m_pStackBase; // entries of 0x60 bytes (the Wii's mulli)
    static void *ClipStackPop()
    {
        m_nStackCount--;
        return m_pStackBase + m_nStackCount * 0x60;
    }
};

// Wii: the classes whose native method tables CleanAllNativeFunctions empties, in its order.
// Only that member is declared; the others have headers.
class AptXml { public: static void CleanNativeFunctions(); };          // 0x3B0F28
class AptXmlNode { public: static void CleanNativeFunctions(); };      // 0x3B1E40

void AptAllocatorInitialize(unsigned int a, unsigned int b, unsigned int c, unsigned int d); // 0x361388
void AptAllocatorShutdown();             // 0x361460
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
void *AptNonGCAllocSaveSize(unsigned int size);  // 0x363998: the size goes in the word before

#endif
