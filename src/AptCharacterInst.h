#ifndef APTCHARACTERINST_H
#define APTCHARACTERINST_H

#include "common/types.h"
#include "AptValue.h"
#include "AptValueGCAllocator.h"
#include "AptSharedPtr.h"

struct AptControlRemoveObject2;
class AptNativeHash;
class AptValue;
class EAStringC;
class AptCIH;
class AptCharacter;
class AptEventActionSet;
class AptRenderingContext;
struct AptRect;

// Wii: AptMaskRenderOperation, how render treats mask layers. Callers pass 0.
enum AptMaskRenderOperation {
    AptMaskRenderOperation_Unnamed
};

// Wii: AptMatrix, a 2D transform: a b c d, then the translation.
struct AptMatrix {
    float a, b, c, d; // 0x0
    float tx, ty;     // 0x10
};

// Wii: AptCXForm, a colour transform: four multipliers, then four offsets.
struct AptCXForm {
    float mMul[4]; // 0x00
    float mAdd[4]; // 0x10
};

// Wii: AptCharacterInst (AptCharacter.cpp), what a placed character holds: its members. On
// PS2 the vptr comes after the 0x14 bytes of fields, so it is at +0x14 (Wii +0xC). Only what
// callers use is declared.
class AptCharacterInst {
public:
    int field_0x0;               // 0x00: the Wii constructor stores -1
    int field_0x4;               // 0x04
    AptCharacter *mCharacter;    // 0x08: what it is an instance of (AptCIH::gotoState)
    AptNativeHash *mNativeHash;  // 0x0C: Wii GetNativeHash (Wii +0x10)
    unsigned char field_0x10;    // 0x10

    virtual void PreDestroy();
    virtual ~AptCharacterInst();
    virtual void DestroyGCPointers();

    AptNativeHash *GetNativeHash() const { return mNativeHash; }

    static void CleanNativeFunctions(); // 0x382688

    // The movie clip's script methods.
    static AptValue *_gotoAndX(AptValue *self, int count, int play); // 0x382548
    static AptValue *sMethod_gotoAndStop(AptValue *self, int count);          // 0x382C90
    static AptValue *sMethod_gotoAndPlay(AptValue *self, int count);          // 0x382CB0
    static AptValue *sMethod_attachMovie(AptValue *self, int count);          // 0x382CD0
    static AptValue *sMethod_loadMovie(AptValue *self, int count);            // 0x382FE0
    static AptValue *sMethod_unloadMovie(AptValue *self, int count);          // 0x3831D0
    static AptValue *sMethod_duplicateMovieClip(AptValue *self, int count);   // 0x3832A8
    static AptValue *sMethod_removeMovieClip(AptValue *self, int count);      // 0x383358
    static AptValue *sMethod_removeTextField(AptValue *self, int count);      // 0x3833D0
    static AptValue *sMethod_createTextField(AptValue *self, int count);      // 0x383448
    static AptValue *sMethod_getDepth(AptValue *self, int count);             // 0x3837D0
    static AptValue *sMethod_swapDepths(AptValue *self, int count);           // 0x3838D8
    static AptValue *sMethod_setMask(AptValue *self, int count);              // 0x383C40
    static AptValue *sMethod_getBounds(AptValue *self, int count);            // 0x383D40
    static AptValue *sMethod_startDrag(AptValue *self, int count);            // 0x384150
    static AptValue *sMethod_hitTest(AptValue *self, int count);              // 0x384328
    static AptValue *sMethod_createEmptyMovieClip(AptValue *self, int count); // 0x384760
    static AptValue *sMethod_loadVariables(AptValue *self, int count);        // 0x384920
    static AptValue *sMethod_stop(AptValue *self, int count);                 // 0x3849D0
    static AptValue *sMethod_play(AptValue *self, int count);                 // 0x384A80
    static AptValue *sMethod_nextFrame(AptValue *self, int count);            // 0x384B28
    static AptValue *sMethod_prevFrame(AptValue *self, int count);            // 0x384B78
    static AptValue *sMethod_getBytesTotal(AptValue *self, int count);        // 0x384BC8
    static AptValue *sMethod_getBytesLoaded(AptValue *self, int count);       // 0x384E30

    static AptValue *objectMemberLookup(AptValue *context, const EAStringC *name); // 0x386160
    static int objectMemberSet(AptValue *context, const EAStringC *name, AptValue *value); // 0x384FF0
};

struct AptMovieclipInformation;
struct AptnCXForm;
// Wii: _convertToCXForm, a colour transform from its packed timeline form.
void _convertToCXForm(AptCXForm *out, AptnCXForm *in); // 0x3935E0

// Wii: what a sprite's timeline places at one depth: +0x4 describes the placement.
struct AptPseudoPlacement {
    // Set when the placement names a character: ReplaceDisplyListItem then replaces the
    // instance outright.
    AptCharacter *mCharacter;      // 0x00
    AptMatrix *mMatrix;            // 0x04: with flag 4
    AptnCXForm *mCXForm;           // 0x08: with flag 8
    AptEventActionSet *mActions;   // 0x0C
    float mRatio;                  // 0x10
    int mFlags;                    // 0x14
    short field_0x18;              // 0x18: copied to the instance's AptCIH::mFlags17
    short mClipDepth;              // 0x1A
};
struct AptPseudoItem {
    u8 pad_0x0[0x4];
    int mFlags;                    // 0x04: 0x20, it has a name
    u8 pad_0x8[0x4];
    int mFrame;                    // 0x0C: AddToDisplayList runs the init actions up to it
    u8 pad_0x10[0x24];
    const char *mName;             // 0x34
};
// Wii: AptPseudoCIH_t; the game's __PRETTY_FUNCTION__ strings spell it AptPseudoCIHT.
struct AptPseudoCIHT {
    AptPseudoItem *mItem;           // 0x0
    AptPseudoPlacement *mPlacement; // 0x4
    u8 pad_0x8[0x8];
    int mDepth;                     // 0x10
};

// Wii: AptDisplayListState (AptDisplayList.cpp), the children a sprite shows: one word, a
// list head. The head is a bare AptCIH of type 0x2E made by the constructor; the children
// hang off its mNext (AptCIH +0x54) in depth order, each with mPrev (+0x50) behind it.
// 4 bytes: the constructor allocates 4 from the non-GC pool, and the destructor frees 4.
class AptDisplayListState {
public:
    AptCIH *mHead; // 0x0

    // Wii __nw__/__dl__19AptDisplayListState, inlined on PS2.
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }

    AptDisplayListState();  // 0x395570
    ~AptDisplayListState(); // 0x395730
    // The child at depth, or with that name if name isn't 0: *found gets it (0 if none) and
    // *before the child it follows (the head if none), where a new one would go.
    void findInst(int depth, const EAStringC *name, AptCIH **before, AptCIH **found); // 0x392820
    void RegisterReferences(const AptValue *owner) const; // 0x392970
    AptCIH *insert(AptCIH *after, AptCIH *cih);            // 0x3929D8
    AptCIH *insert(int depth, AptVirtualFunctionTable_Indices type, AptCharacterInst *inst); // 0x392AE0
    AptCIH *insert(int depth, AptCIH *cih);                // 0x392C78
    static AptCIH *remove(AptCIH *cih);                    // 0x392D00: unlinks it
    void GetMovieclipInfo(AptMovieclipInformation *info);  // 0x395528
};

// Wii: AptDisplayList (AptDisplayList.cpp), what a sprite or button shows: one word, its
// AptDisplayListState (the constructor's only store).
class AptDisplayList {
public:
    AptDisplayListState *mState; // 0x0

    AptDisplayList();  // 0x394590
    ~AptDisplayList(); // 0x3945D0
    void removeObject(AptCIH *cih);       // 0x394420
    void removeObject(int depth);         // 0x3944D8
    void removeObject(AptControlRemoveObject2 *control); // 0x394518
    void removeClonedObject(AptCIH *cih); // 0x394538
    void render(AptRenderingContext *context, AptMaskRenderOperation operation); // 0x3948F0
    void tick();                          // 0x394C48
    // The default shows in the game's __PRETTY_FUNCTION__, "clear(bool = false)".
    void clear(bool keepPersistent = false); // 0x394D48
    void PreDestroy();                    // 0x394E78
    AptDisplayListState *getState();      // 0x394EB8
    void RemoveFromDisplayList(AptNativeHash *hash, AptCIH *cih); // 0x394EC0
    AptCIH *placeObjectNCXForm(AptCIH *parent, int depth, AptCharacter *character,
                               const EAStringC *name, AptCIH *owner, int flags, int clipDepth,
                               AptnCXForm *cxform, AptMatrix *matrix, AptEventActionSet *actions,
                               float ratio); // 0x393850
    AptCIH *placeObject(AptCIH *parent, int depth, AptCharacter *character, const EAStringC *name,
                        AptCIH *owner, int flags, int clipDepth, AptCXForm *cxform,
                        AptMatrix *matrix, AptEventActionSet *actions, float ratio,
                        AptValue *initObject); // 0x393C88
    AptCIH *placeObject(AptPseudoCIHT *pseudo, AptCIH *parent); // 0x394298
    void _getBoundingRect(AptRenderingContext *context, AptRect *rect); // 0x394B70
    AptCIH *AddToDisplayList(AptNativeHash *hash, AptPseudoCIHT *pseudo, AptCIH *parent); // 0x394EE0
    void ReplaceDisplyListItem(AptNativeHash *hash, AptCIH *cih, AptPseudoCIHT *pseudo,
                               AptCIH *parent); // 0x394FE8
};

// Wii: AptControlRemoveObject2, a RemoveObject2 tag of a sprite's timeline: the depth.
struct AptControlRemoveObject2 {
    int mDepth; // 0x0
};

// Wii: AptSpriteInstBase, the character instance of a sprite or movie clip: what
// AptCIH::getSpriteInstBase returns for those kinds.
class AptSpriteInstBase : public AptCharacterInst {
public:
    int mCurrentFrame;           // 0x18: the next/prevFrame actions step it
    // The clip events this sprite has actions for, in the low 24 bits (the Wii's top 24).
    int mClipActions : 24;       // 0x1C
    int mFlag24 : 1;             // bit 24
    int mPlaying : 1;            // bit 25: the play action sets it, stop and next/prevFrame clear it
    int mFlags0x1c : 6;          // bits 26-31
    u8 pad_0x20[0x4];
    AptDisplayList mDisplayList; // 0x24

    // Wii: AptCharacterSpriteInstBase::HasClipAction, out of line there.
    int HasClipAction(int events) const { return mClipActions & events; }
};

// Wii: AptCharacterSpriteInst, a movie clip's.
class AptSpriteInst : public AptSpriteInstBase {
public:
    u8 pad_0x28[0x4];
    int field_0x2C; // 0x2C: createEmptyMovieClip sets it
};

// Wii: AptCharacterAnimationInst, a whole movie's.
class AptAnimationInst : public AptSpriteInstBase {
public:
    u8 pad_0x28[0xC];
    AptSharedPtr<AptFile> mFile; // 0x34
};

// Wii: AptCharacterButtonRecord, one entry of a button's record table, 0x44 bytes on both
// builds (AptCIH::gotoState steps through it).
struct AptButtonRecord {
    int mStates;              // 0x00  the AptCharacterButtonRecordState bits it shows in
    AptCharacter *mCharacter; // 0x04
    int field_0x8;            // 0x08
    AptMatrix mMatrix;        // 0x0C
    AptCXForm mCXForm;        // 0x24
};

// Wii: AptMovie, a sprite's timeline: what every AptCharacter that plays starts with.
class AptMovie {
public:
    int field_0x0; // 0x0: createEmptyMovieClip makes an empty timeline of three zeros
    int field_0x4; // 0x4
    int field_0x8; // 0x8

    // The frame a label names, counted from 0, or -1.
    int labelToFrame(const EAStringC *label); // 0x3A23E0
};

// Wii: AptCharacterAnimation, a movie's definition; only what callers use.
class AptCharacterAnimation : public AptMovie {
public:
    // A character another movie provides.
    struct Import {
        const char *mMovie; // 0x0
        const char *mName;  // 0x4
        int mCharacter;     // 0x8: its index in mCharacters
        void *field_0xC;    // 0xC
    };
    // A character the movie exports for scripts to find by name.
    struct Export {
        const char *mName; // 0x0
        int mCharacter;    // 0x4: its index in mCharacters
    };
    int mCharacterCount;        // 0x0C
    AptCharacter **mCharacters; // 0x10: the first is the movie itself (createEmptyMovieClip)
    int mWidth;                 // 0x14 (AptGetAnimationSize)
    int mHeight;                // 0x18
    u8 pad_0x1c[0x4];
    int mImportCount;           // 0x20
    Import *mImports;           // 0x24
    int mExportCount;           // 0x28
    Export *mExports;           // 0x2C

    void ExecuteInitActions(AptCIH *cih, int frame); // 0x37DEF8
};

// A text field's definition, as createTextField fills it.
struct AptTextDefinition {
    float x1;         // 0x00
    float y1;         // 0x04
    float x2;         // 0x08
    float y2;         // 0x0C
    int mFont;        // 0x10: the index of its font in the movie's characters, -1 for none
    int field_0x14;   // 0x14
    int field_0x18;   // 0x18
    float mFontSize;  // 0x1C
    int field_0x20;   // 0x20
    int field_0x24;   // 0x24
    int field_0x28;   // 0x28
    int field_0x2C;   // 0x2C
    int field_0x30;   // 0x30
};

struct AptButtonDefinition {
    u8 pad_0x0[0x24];
    int mRecordCount;          // 0x24
    AptButtonRecord *mRecords; // 0x28
};

// Wii: AptCharacter, the definition an instance is made from; 0x40 bytes.
class AptCharacter {
public:
    int mType;             // 0x00: 2 a text field, 3 a font, 5 a sprite, 6 a sound
    AptCharacter *mOwner;  // 0x04: the movie it belongs to
    union {
        void *mSound;                       // 0x08: what the game plays
        AptTextDefinition mText;
        AptButtonDefinition mButton;
        AptMovie mMovie;
        AptCharacterAnimation mAnimation;
        char mSize[0x38];
    };

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
};

// Wii: AptCharacterButtonInst, a button's instance: its state and what it shows in it.
class AptButtonInst : public AptCharacterInst {
public:
    int mState;                  // 0x18
    AptDisplayList mDisplayList; // 0x1C
};

// Wii: AptCharacterTextInst, a text field's instance; only what createTextField sets.
class AptTextInst : public AptCharacterInst {
public:
    u8 pad_0x18[0xC];
    int field_0x24;           // 0x24
    u8 pad_0x28[0x8];
    unsigned int field_0x30;  // 0x30: a colour, white to begin with
    unsigned int field_0x34;  // 0x34: a colour, black to begin with
    u8 pad_0x38[0x4];
    int field_0x3C;           // 0x3C: the definition's field_0x14
    u8 pad_0x40[0x4];
    float field_0x44;         // 0x44
    float field_0x48;         // 0x48
    u8 pad_0x4c[0x4];
    float mX1;                // 0x50: the definition's box
    float mY1;                // 0x54
    float mX2;                // 0x58
    float mY2;                // 0x5C
    float mFontSize;          // 0x60
    int mFont;                // 0x64
    u8 pad_0x68[0x4];
    int field_0x6C;           // 0x6C
    u8 pad_0x70[0x4];
    int mFlag0 : 1;           // 0x74
    int mFlag1 : 1;
    int mFlag2 : 1;
    int mFlags3 : 29;
};

#endif
