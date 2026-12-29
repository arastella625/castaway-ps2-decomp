#ifndef GAME_APTAUX_H
#define GAME_APTAUX_H

#include "Apt.h"
#include "AptFile.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EString.h"
#include "common/eastl.h"
#include "common/types.h"

class ERC;
class EShader;
class ERTexture;
class FlashBigFile;
class UIObjectBase;
class EClock;
class PSystem;
class AptParagraph;

// The game's side of Apt, the Flash player: the callbacks AptAuxPCEorGL_Initialize puts in
// gAptFuncs, and the queue that loads movies. Function names are the Wii's (all in one source
// there); each callback is proven by its slot, which both builds fill in the same order. Field
// names without a Wii one are ours.

// Wii: AptAuxUnit, one batch of triangles of a shape. type 1 is one colour, 4 and 5 have a texture.
struct AptAuxUnit {
    int mType;           // 0x00
    int mTriangles;      // 0x04
    float *mVertices;    // 0x08  x and y, three to a triangle
    u32 mColour;         // 0x0C  0xAARRGGBB
    u8 pad_0x10[0x40];
    int mTextureId;      // 0x50  the character that is its texture
    int mTexture;        // 0x54  that texture, once bindTexture has it
    float mTexCoords[1]; // 0x58  the texture coordinates, picked by a table (DrawTriTiledClipped)
};

// Wii: AptRenderingUnit's data, a shape: loadRenderingUnit gives Apt its address as the handle.
struct AptAuxShape {
    int mCharacter;      // 0x0
    int mUnitCount;      // 0x4
    AptAuxUnit **mUnits; // 0x8
};

// The .geo file of a movie. Its pointers are offsets until _loadGeometry adds the file's address.
struct AptAuxGeometry {
    struct TextureEntry {
        int mCharacter; // 0x0
        int mIndex;     // 0x4  into mTextures
    };

    u8 pad_0x0[0x18];
    int mShapeCount;             // 0x18
    AptAuxShape *mShapes;        // 0x1C
    int mTextureCount;           // 0x20
    TextureEntry *mTextureTable; // 0x24
    u32 *mTextures;              // 0x28  the texture loaded for each, or 0xFFFFFFFF
};

// Wii's name; the values are what _loadGeometry and bindTexture pass.
enum AptAuxCharacterType { kAptAuxShape = 1, kAptAuxTexture = 2 };

// Wii: AptAuxIDToChar, what a character's id stands for: a shape's address or a texture's number.
struct AptAuxIDToChar {
    AptAuxCharacterType mType; // 0x0
    void *mData;               // 0x4

    AptAuxIDToChar() : mType((AptAuxCharacterType)0), mData(0) {}
    AptAuxIDToChar(AptAuxCharacterType type, void *data) : mType(type), mData(data) {}
    AptAuxCharacterType GetType() const { return mType; }
    void *GetData() { return mData; }
};

typedef eastl::vector<AptAuxIDToChar, eastl::allocator> AptAuxCharacterList;

// Wii: AptAuxLayerInfo, a loaded movie: Apt's handle for it.
struct AptAuxLayerInfo {
    int mUsed;                       // 0x00
    FlashBigFile *mBigFile;          // 0x04
    AptAuxGeometry *mGeometry;       // 0x08
    AptAuxCharacterList mCharacters; // 0x0C
    void *mData;                     // 0x1C  the .apt file
};
STATIC_ASSERT(AptAuxLayerInfo_size, sizeof(AptAuxLayerInfo) == 0x20);

// A movie being loaded. Name ours.
struct AptAuxLoad {
    char mName[0x100];           // 0x000
    AptAuxLayerInfo *mLayer;     // 0x100
    AptSharedPtr<AptFile> mFile; // 0x104
    void *mData;                 // 0x108  the .apt file
    void *mConstants;            // 0x10C  the .const file
};
STATIC_ASSERT(AptAuxLoad_size, sizeof(AptAuxLoad) == 0x110);

// Wii: LoadingFlashItems, an entry of the loading queue.
struct LoadingFlashItems {
    AptAuxLoad *mLoad; // 0x0
    u32 mId;           // 0x4  the ERFlash resource's
    EString *mName;    // 0x8  the movie's name without its folder
};

// Wii: Queue<T, N>, a ring of N entries; both counters only go up.
template <class T, int N>
class Queue {
public:
    T mItems[N]; // 0x000
    u32 mHead;   // 0xC00  for 256 of 12 bytes
    u32 mTail;   // 0xC04

    int Count() const { return mTail - mHead; }
    T &Peek(unsigned int index) { return mItems[(mHead + index) % N]; }
    bool Enqueue(const T &item)
    {
        if (mTail - mHead < N) {
            mItems[mTail % N] = item;
            mTail++;
            return true;
        }
        return false;
    }
    bool Dequeue(T &item)
    {
        if (mHead < mTail) {
            item = mItems[mHead % N];
            mHead++;
            return true;
        }
        return false;
    }
};

extern Queue<LoadingFlashItems, 256> loadingQueue; // 0x512D00
extern AptAuxLoad *aFinishedLoads[256];            // 0x525848
extern int nFinishedLoads;                         // 0x49A708
extern AptAuxLayerInfo gLevelInfo[60];             // 0x511A90

void AptAuxCheckFlashLoadingForBeingDone();                                   // 0x301800
void AptAuxPCEorGL_LoadAnimation(const char *name, AptSharedPtr<AptFile> file); // 0x301A48
void AptAuxPCEorGL_FinishAsyncLoads();                                        // 0x301CB0
void AptAuxPCEorGL_FreeAnimation(void *handle);                               // 0x301DE0
void _loadGeometry(const char *name, AptAuxLayerInfo *layer);                 // 0x2FF3A0

class AptAuxFontList;
// Wii's name: hands Apt the callbacks and clears what they keep. The font list is not used.
void AptAuxPCEorGL_Initialize(int width, int height, AptAuxFontList *fonts); // 0x301E90
extern EClock *aptClock;                    // 0x49A710, Wii's names from here
extern AptSavedInputRecord *gaSavedInputs;  // 0x52583C
extern int gnSavedInputFileSize;            // 0x525840
extern void *savedInputsFile;               // 0x525838
extern const char *gszFlashInitFile;        // 0x49A718: the movie Load waits for
extern int gbFinishedFlashInit;             // 0x49A714
extern UIObjectBase *gAptAuxUiObjects[1];   // 0x525C50, Wii: gpUiObjectList
extern PSystem *g_pTextParticleSystem;      // 0x526CC0

extern "C" void PSystemCreate(PSystem **system, const char *name); // 0x40BD78
extern "C" void PSystemDestroy(PSystem **system);                  // 0x3FFFF8

void *allocateString(AptStringParms *parms);                           // 0x3006B8
void deallocateString(void *string, unsigned int flags);               // 0x344358
void drawStringEor(void *string, AptMaskRenderOperation operation);    // 0x300ED8
void customControlRender(const char *control, const char *variables, void *shape,
                         const char *settings);                        // 0x2FFA20

// Wii: what allocateString makes for a text field.
struct AptAuxString {
    int mUsed;                // 0x00
    u32 mColour;              // 0x04
    float mX1;                // 0x08
    float mY1;                // 0x0C
    float mX2;                // 0x10
    float mY2;                // 0x14
    int mAlign;               // 0x18
    float mFontSize;          // 0x1C
    char *mText;              // 0x20
    AptParagraph *mParagraph; // 0x24
};
extern AptAuxString allocStrings[250]; // 0x526CC8

// Wii's names: Apt's time, in milliseconds.
int Timer_Init(EClock *clock); // 0x34F6E0
void Timer_StartFrame();       // 0x33C948
int Timer_GetTicks();          // 0x34F788: how long the last frame took
// Functions on the Wii.
inline void AptAuxPCEorGL_TimerInit() { Timer_Init(aptClock); }
inline void AptAuxPCEorGL_TimerStartFrame() { Timer_StartFrame(); }
inline int AptAuxPCEorGL_TimerGetTicks() { return Timer_GetTicks(); }

#endif
