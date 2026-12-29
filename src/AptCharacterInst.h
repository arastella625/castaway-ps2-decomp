#ifndef APTCHARACTERINST_H
#define APTCHARACTERINST_H

#pragma interface

#include "common/types.h"
#include "AptNativeHash.h"
#include "AptValue.h"
#include "AptValueGCAllocator.h"
#include "AptSharedPtr.h"

class AptNativeHash;
class AptValue;
class EAStringC;
class AptCIH;
class AptCharacter;
class AptEventActionSet;
class AptRenderingContext;
struct AptConstFile;
class TextFormat;

// Wii: AptMaskRenderOperation, how render treats mask layers. The enumerators' names are ours.
enum AptMaskRenderOperation {
    AptMaskRenderOperation_End = -1, // what the mask covers has been drawn
    AptMaskRenderOperation_None,
    AptMaskRenderOperation_Begin
};

// Wii: AptRect, a bounding box: the corners' x and y. GetProceduralProperty takes the width
// as x2 - x1 and the height as y2 - y1.
struct AptRect {
    float x1; // 0x0
    float y1; // 0x4
    float x2; // 0x8
    float y2; // 0xC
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
    int field_0x0;               // 0x00: -1 at construction, else the depth after a mask's (setMask)
    int field_0x4;               // 0x04: the parent's frame when it was placed, -1 if it has none
    AptCharacter *mCharacter;    // 0x08: what it is an instance of (AptCIH::gotoState)
    AptNativeHash *mNativeHash;  // 0x0C: Wii GetNativeHash (Wii +0x10)
    bool field_0x10;             // 0x10: a byte on Wii, a word here

    // Both inline on Wii and here; AptInlineCopies.cpp has the game's out-of-line copies.
    virtual void PreDestroy();   // 0x389A00
    virtual ~AptCharacterInst(); // 0x389A08
    virtual void DestroyGCPointers();

    AptCharacterInst()
    {
        field_0x0 = -1;
        field_0x10 = false;
        mCharacter = 0;
        mNativeHash = 0;
    }
    void SetNativeHash(AptNativeHash *hash) { mNativeHash = hash; }

    AptNativeHash *GetNativeHash() const { return mNativeHash; }

    static void CleanNativeFunctions(); // 0x382688

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_gotoAndStop; // 0x49E4E8
    static AptValue *psMethod_gotoAndPlay; // 0x49E4EC
    static AptValue *psMethod_attachMovie; // 0x49E4F0
    static AptValue *psMethod_loadMovie; // 0x49E4F4
    static AptValue *psMethod_unloadMovie; // 0x49E4F8
    static AptValue *psMethod_duplicateMovieClip; // 0x49E4FC
    static AptValue *psMethod_removeMovieClip; // 0x49E500
    static AptValue *psMethod_removeTextField; // 0x49E504
    static AptValue *psMethod_createTextField; // 0x49E508
    static AptValue *psMethod_getDepth; // 0x49E50C
    static AptValue *psMethod_swapDepths; // 0x49E510
    static AptValue *psMethod_setMask; // 0x49E514
    static AptValue *psMethod_getBounds; // 0x49E518
    static AptValue *psMethod_startDrag; // 0x49E51C
    static AptValue *psMethod_hitTest; // 0x49E520
    static AptValue *psMethod_createEmptyMovieClip; // 0x49E524
    static AptValue *psMethod_loadVariables; // 0x49E528
    static AptValue *psMethod_stop; // 0x49E52C
    static AptValue *psMethod_play; // 0x49E530
    static AptValue *psMethod_nextFrame; // 0x49E534
    static AptValue *psMethod_prevFrame; // 0x49E538
    static AptValue *psMethod_getBytesTotal; // 0x49E53C
    static AptValue *psMethod_getBytesLoaded; // 0x49E540
    static AptValue *psMethod_setTextFormat; // 0x49E544
    static AptValue *psMethod_getNewTextFormat; // 0x49E548
    static AptValue *psMethod_getTextFormat; // 0x49E54C
    static AptValue *psMethod_localToGlobal; // 0x49E550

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
    static AptValue *sMethod_setTextFormat(AptValue *self, int count);        // 0x3888E0
    static AptValue *sMethod_getNewTextFormat(AptValue *self, int count);     // 0x388BE8
    static AptValue *sMethod_getTextFormat(AptValue *self, int count);        // 0x389048
    static AptValue *sMethod_localToGlobal(AptValue *self, int count);        // 0x389678

    static AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name); // 0x386160
    static int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value); // 0x384FF0
};

#ifndef APT_DEFINES_INLINE_COPIES
inline void AptCharacterInst::PreDestroy() {}
inline AptCharacterInst::~AptCharacterInst()
{
    delete mNativeHash;
}
#endif

// Wii: AptMovieclipInformation, how many instances of each kind a clip shows. Names ours.
struct AptMovieclipInformation {
    int mAnimations;  // 0x00
    int mSprites;     // 0x04
    int mButtons;     // 0x08
    int mStaticTexts; // 0x0C
    int mTexts;       // 0x10
    int mMorphs;      // 0x14
    int mShapes;      // 0x18
};
struct AptnCXForm;
// Wii: _convertToCXForm, a colour transform from its packed timeline form.
void _convertToCXForm(AptCXForm *out, AptnCXForm *in); // 0x3935E0

// Wii: AptnCXForm, a colour transform as the file packs it.
struct AptnCXForm {
    unsigned int mMul; // 0x0
    unsigned int mAdd; // 0x4
};

// Wii: AptEventActionSet, the handlers a placement gives its clip.
struct AptEventAction {
    int mEvents;            // 0x0: a mask of clip events
    int mKey;               // 0x4: name ours, not read yet
    unsigned char *mStream; // 0x8
};
class AptEventActionSet {
public:
    int mCount;               // 0x0
    AptEventAction *mActions; // 0x4
};

// Wii: AptControlPlaceObject2, a tag that puts a character at a depth or moves the one there.
struct AptControlPlaceObject2 {
    int mFlags;                  // 0x00: 1 moves, 2 has a character, 4 a matrix, 8 a colour, 0x10 a
                                 //       ratio, 0x20 a name, 0x80 handlers
    int mDepth;                  // 0x04
    int mCharacter;              // 0x08: -1 for none
    AptMatrix mMatrix;           // 0x0C
    AptnCXForm mCXForm;          // 0x24
    float mRatio;                // 0x2C
    char *mName;                 // 0x30
    int mClipDepth;              // 0x34
    AptEventActionSet *mActions; // 0x38
};

// Wii: AptControlRemoveObject2, a RemoveObject2 tag of a sprite's timeline: the depth.
struct AptControlRemoveObject2 {
    int mDepth; // 0x0
};

enum AptControlType {
    AptControlType_Actions = 1,
    AptControlType_Label = 2,
    AptControlType_Place = 3,
    AptControlType_Remove = 4,
    AptControlType_Background = 5,
    AptControlType_Sound = 6,
    AptControlType_InitActions = 8
};

// Wii: AptControl, a tag of a frame. The names of the types and of the union's members are ours.
struct AptControl {
    int mType; // 0x0
    union {    // 0x4
        unsigned char *mStream; // the frame's actions, an AptActionBlock
        char *mLabel;
        AptControlPlaceObject2 mPlace;
        AptControlRemoveObject2 mRemove;
        unsigned int mColour; // the background's
        int mSound;           // the character's index
        struct {
            int mSprite;             // negative once run
            unsigned char *mActions; // 0x8
        } mInit;
    };
};

// Wii: AptPseudoData_t, what a placement in a frame that is skipped over leaves to be done
// (mergeState), 0x1C bytes. The PS2's spelling of AptPseudoCIH_t suggests this one's.
struct AptPseudoDataT {
    // Set when the placement names a character: ReplaceDisplyListItem then replaces the
    // instance outright.
    AptCharacter *mCharacter;      // 0x00
    AptMatrix *mMatrix;            // 0x04: with flag 4
    AptnCXForm *mCXForm;           // 0x08: with flag 8
    AptEventActionSet *mActions;   // 0x0C
    float mRatio;                  // 0x10
    int mFlags;                    // 0x14
    short mFrame;                  // 0x18: goes to the instance's AptCIH::mFrame
    short mClipDepth;              // 0x1A

    AptPseudoDataT(AptControl *control, int frame, AptCharacter *character); // 0x3924D8
    ~AptPseudoDataT()
    {
        mCharacter = 0;
        mMatrix = 0;
        mCXForm = 0;
    }
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x38D2C8
};

// Wii: AptPseudoCIH_t; the game's __PRETTY_FUNCTION__ strings spell it AptPseudoCIHT.
struct AptPseudoCIHT {
    AptControl *mControl;  // 0x0
    AptPseudoDataT *mData; // 0x4: only for a placement
    AptPseudoCIHT *mNext;  // 0x8
    AptPseudoCIHT *mPrev;  // 0xC
    int mDepth;            // 0x10

    AptPseudoCIHT(AptControl *control, int frame, int depth, AptCharacter *character); // 0x392560
    ~AptPseudoCIHT()
    {
        mControl = 0;
        mNext = 0;
        mPrev = 0;
        if (mData) {
            delete mData;
            mData = 0;
        }
    }
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x38D2F8
};

// Wii: AptPseudoDisplayList, what the frames a sprite skips would have placed, in depth order.
class AptPseudoDisplayList {
public:
    AptPseudoCIHT *mHead; // 0x0: an empty one
    AptCIH *mSprite;      // 0x4

    AptPseudoDisplayList(AptCIH *sprite)
    {
        mHead = new AptPseudoCIHT(0, 0, 0, 0);
        mSprite = sprite;
    }
    ~AptPseudoDisplayList()
    {
        ClearList();
        delete mHead;
    }
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x38D328
    void ClearList();                                            // 0x392600
    // *found gets the item at depth (0 if none) and *before the one it follows.
    void FindInst(int depth, AptPseudoCIHT **before, AptPseudoCIHT **found); // 0x392688
    AptPseudoCIHT *GetFirstItem() { return mHead->mNext; }
    // Wii: the type of instance a character of that type makes.
    static int CharTypeToAptVFT(int type)
    {
        switch (type) {
        case 5:
            return 0xd;
        case 4:
            return 0xe;
        case 2:
            return 0xf;
        case 1:
            return 0xc;
        }
        return 3;
    }
    void Insert(AptPseudoCIHT *item);                        // 0x3926D8: in place of one at its depth
    void Insert(AptPseudoCIHT *before, AptPseudoCIHT *item); // 0x392770
    void Remove(AptPseudoCIHT *item);                        // 0x392790
    AptCIH *GetParentSprite() { return mSprite; }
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
    // Finds or makes the instance at depth: *out gets it, and *isNew whether it was made. A
    // replaced one goes if replace is set.
    void instantiateCharacter(int depth, AptCharacter *character, const AptNativeString *name,
                              AptCIH *parent, int replace, int clipDepth, AptCIH **out, int *isNew); // 0x392D38
    // Lists a new button, or a sprite whose handlers want input or every frame, in the pool's sets.
    void _addToSetCaches(AptCIH *cih, int isNew); // 0x393940
    // Makes the list what the skipped frames would have left.
    void mergeState(AptPseudoDisplayList *list, AptNativeHash *hash, bool forward); // 0x3950E0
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
    AptCIH *placeObject(AptControlPlaceObject2 *control, AptCIH *parent); // 0x393FA0
    AptCIH *placeObject(AptPseudoCIHT *pseudo, AptCIH *parent);           // 0x394298
    void _getBoundingRect(AptRenderingContext *context, AptRect *rect); // 0x394B70
    AptCIH *AddToDisplayList(AptNativeHash *hash, AptPseudoCIHT *pseudo, AptCIH *parent); // 0x394EE0
    void ReplaceDisplyListItem(AptNativeHash *hash, AptCIH *cih, AptPseudoCIHT *pseudo,
                               AptCIH *parent); // 0x394FE8
};

// Wii: AptCharacterSpriteInstBase, the character instance of a sprite or movie clip: what
// AptCIH::getSpriteInstBase returns for those kinds.
class AptCharacterSpriteInstBase : public AptCharacterInst {
public:
    int mCurrentFrame;           // 0x18: the next/prevFrame actions step it
    // The clip events this sprite has actions for, in the low 24 bits (the Wii's top 24).
    int mClipActions : 24;       // 0x1C
    int mFlag24 : 1;             // bit 24
    int mPlaying : 1;            // bit 25: the play action sets it, stop and next/prevFrame clear it
    unsigned int mCustomRender : 2; // bits 26-27: 0 not looked up yet, 1 the game draws it, 2 not
    int mFlags28 : 4;            // bits 28-31, which the constructor leaves alone
    AptEventActionSet *mActions; // 0x20: the handlers its placement gave it (_doCloneSprite)
    AptDisplayList mDisplayList; // 0x24
    int field_0x28;              // 0x28
    int mOwnsCharacter;          // 0x2C: 1 after createEmptyMovieClip: the destructor frees mCharacter

    AptCharacterSpriteInstBase();          // 0x381AA8
    virtual void PreDestroy();             // 0x381C98
    virtual ~AptCharacterSpriteInstBase(); // 0x381C00

    // Wii: AptCharacterSpriteInstBase::HasClipAction, out of line there.
    int HasClipAction(int events) const { return mClipActions & events; }
    void SetClipAction(int events) { mClipActions |= events; }
    void RemoveClipAction(int events) { mClipActions &= ~events; }
};

// Wii: AptCharacterAnimationInst, a whole movie's.
class AptCharacterAnimationInst : public AptCharacterSpriteInstBase {
public:
    unsigned int mLeftoverTime;  // 0x30: milliseconds short of a frame (_tick)
    AptSharedPtr<AptFile> mFile; // 0x34

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }

    AptCharacterAnimationInst(AptSharedPtr<AptFile> file); // 0x37C320
    virtual void PreDestroy();                             // 0x37C468
    virtual ~AptCharacterAnimationInst();                  // 0x37C3B8

    // From the ":n" the file starts with; 6 if it has none.
    int getSwfVersion(); // 0x37C438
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
    struct Frame {
        int mControlCount;   // 0x0
        AptControl **mControls; // 0x4
    };
    // createEmptyMovieClip makes an empty timeline of three zeros.
    int mFrameCount; // 0x0
    Frame *mFrames;  // 0x4
    AptNativeHash *mLabels; // 0x8: the frames' numbers by name

    // The frame a label names, counted from 0, or -1.
    int labelToFrame(const EAStringC *label); // 0x3A23E0
    // Turns the offsets in the frames into pointers, and back.
    void resolve(unsigned char *data, AptConstFile *constants, int *count); // 0x3A1620
    void unresolve(unsigned char *data, int *count);                        // 0x3A1A10
    // Notes what the frame places and removes, for a jump over it.
    void DoTemporaryFrameControls(AptPseudoDisplayList *list, int frame); // 0x3A1D00
    // Runs the frame's init actions, then does all its tags but the actions.
    void doFrameControls(AptDisplayList *list, AptCIH *cih, int frame); // 0x3A1F80
    void runFrameActions(AptCIH *cih, int frame);                       // 0x3A21D8
    void queueFrameActions(AptCIH *cih, int frame);                     // 0x3A22F0
};

// Wii: AptCharacterAnimation, a movie's definition; only what callers use.
class AptCharacterAnimation : public AptMovie {
public:
    // A character another movie provides.
    struct Import {
        const char *mMovie; // 0x0
        const char *mName;  // 0x4
        int mCharacter;     // 0x8: its index in mCharacters
        AptSharedPtr<AptFile> mFile; // 0xC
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
    int mFrameTime;             // 0x1C: milliseconds a frame (_tick)
    int mImportCount;           // 0x20
    Import *mImports;           // 0x24
    int mExportCount;           // 0x28
    Export *mExports;           // 0x2C
    int field_0x30;             // 0x30: resolveStream's and unresolveStream's

    // Turns the offsets in a movie as loaded into pointers and loads what it imports.
    void Fixup(void *data, AptConstFile *constants, void *handle);   // 0x37B520
    void Resolve(void *data, AptConstFile *constants, void *handle); // 0x37BA98
    void Unresolve(void *data);            // 0x37BB68
    int UnmapCharacter(AptCharacter *character); // 0x37BAF0: its index, or -1
    void Link(AptCharacter *movie, void *handle); // 0x37C488: indices to pointers
    int IsImport(int character);           // 0x37BB28: the import that provides it, or -1
    int GetIDFromImportFile(int import);   // 0x37DE48: the character in the import's own movie
    void ExecuteInitActions(AptCIH *cih, int character); // 0x37DEF8
    void ExecuteInitAction(AptCIH *cih, int character);  // 0x37E038
    void ExportClassDefinitionAssets(AptCIH *cih);       // 0x37E158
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
    const char *mText;     // 0x2C: what it shows at first
    const char *mVariable; // 0x30: the script variable it shows
};

// A font's: its glyphs are shapes.
struct AptFontDefinition {
    const char *mName;      // 0x0
    int mGlyphCount;        // 0x4
    AptCharacter **mGlyphs; // 0x8
};

// A shape that changes into another.
struct AptMorphDefinition {
    AptCharacter *mStart; // 0x0
    AptCharacter *mEnd;   // 0x4
};

// A glyph of a fixed text: its index in the font, and how far on the next one is, in
// twentieths.
struct AptStaticTextGlyph {
    short mGlyph;   // 0x0
    short mAdvance; // 0x2
};

// A run of a fixed text in one font, colour and size.
struct AptStaticTextRecord {
    int mFont;                   // 0x00: the index of its font in the movie's characters
    AptCXForm mCXForm;           // 0x04
    float mX;                    // 0x24
    float mY;                    // 0x28
    float mScale;                // 0x2C
    int mGlyphCount;             // 0x30
    AptStaticTextGlyph *mGlyphs; // 0x34
};

struct AptStaticTextDefinition {
    AptRect mBounds;               // 0x08 in the character
    AptMatrix mMatrix;             // 0x18
    int mRecordCount;              // 0x30
    AptStaticTextRecord *mRecords; // 0x34
};

struct AptShapeDefinition {
    AptRect mBounds;   // 0x00
    void *mShape;      // 0x10: what the game draws
};

// What a button does: when, and the actions.
struct AptButtonAction {
    int mConditions;        // 0x0
    unsigned char *mStream; // 0x4
};

struct AptButtonDefinition {
    u8 pad_0x0[0x1C];
    void *field_0x1C;          // 0x1C
    void *field_0x20;          // 0x20
    int mRecordCount;          // 0x24
    AptButtonRecord *mRecords; // 0x28
    int mActionCount;          // 0x2C
    AptButtonAction *mActions; // 0x30
    AptCharacter **mSounds;    // 0x34: four sounds, any of them 0
};

// Wii: AptCharacter, the definition an instance is made from; 0x40 bytes.
class AptCharacter {
public:
    int mType;             // 0x00: 1 a shape, 2 a text field, 3 a font, 4 a button, 5 a sprite,
                           // 6 a sound, 7 a bitmap, 8 a morph, 9 a movie, 10 fixed text
    AptCharacter *mOwner;  // 0x04: the movie it belongs to
    union {
        void *mSound;                       // 0x08: what the game plays
        void *mBitmap;                      // 0x08: of type 7, the game's too
        AptFontDefinition mFont;
        AptMorphDefinition mMorph;
        AptStaticTextDefinition mStaticText;
        AptTextDefinition mText;
        AptButtonDefinition mButton;
        AptMovie mMovie;
        AptShapeDefinition mShape;
        AptCharacterAnimation mAnimation;
        char mSize[0x38];
    };

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }

    // The game draws the shapes; matrix, if any, applies to this one only.
    void render(AptRenderingContext *context, AptMaskRenderOperation operation,
                AptMatrix *matrix); // 0x381968
    void _getBoundingRect(AptRenderingContext *context, AptRect *rect, AptMatrix *matrix); // 0x3819F8
};

// Wii: AptCharacterButtonInst, a button's instance: its state and what it shows in it. Its
// destructor (0x3BAEE8) is implicit.
class AptCharacterButtonInst : public AptCharacterInst {
public:
    int mState;                  // 0x18
    AptDisplayList mDisplayList; // 0x1C

    AptCharacterButtonInst() { SetNativeHash(new AptNativeHash(4)); }
    virtual void PreDestroy();         // 0x3BAEC0

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
};

// Wii: AptCharacterMorphInst, a morph's instance.
class AptCharacterMorphInst : public AptCharacterInst {
public:
    float mRatio; // 0x18: how far it has changed

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
    virtual ~AptCharacterMorphInst(); // 0x395880
};

// Wii: AptCharacterShapeInst, a shape's instance.
class AptCharacterShapeInst : public AptCharacterInst {
public:
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
    virtual ~AptCharacterShapeInst(); // 0x3957B0
};

// Wii: AptCharacterStaticTextInst, a fixed text's instance.
class AptCharacterStaticTextInst : public AptCharacterInst {
public:
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
    virtual ~AptCharacterStaticTextInst(); // 0x395818
};

// Wii: AptCharacterSpriteInst, a movie clip's instance.
class AptCharacterSpriteInst : public AptCharacterSpriteInstBase {
public:
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
};

// Wii: AptCharacterTextInst, a text field's instance; only what createTextField sets.
class AptCharacterTextInst : public AptCharacterInst {
public:
    EAStringC mText;          // 0x18
    EAStringC mVariable;      // 0x1C: the script variable it shows, or text after a '$'
    void *mString;            // 0x20: what the game made to draw it
    int field_0x24;           // 0x24: its colour
    int mMaxScroll;           // 0x28
    int mScroll;              // 0x2C
    unsigned int field_0x30;  // 0x30: a colour, white to begin with
    unsigned int field_0x34;  // 0x34: a colour, black to begin with
    int mAutoSize;            // 0x38: 1 to 3: which edge stays as it grows, 3 for none
    int field_0x3C;           // 0x3C: the definition's field_0x14
    int field_0x40;           // 0x40
    float field_0x44;         // 0x44
    float field_0x48;         // 0x48
    float field_0x4C;         // 0x4C
    float mX1;                // 0x50: the definition's box
    float mY1;                // 0x54
    float mX2;                // 0x58
    float mY2;                // 0x5C
    float mFontSize;          // 0x60
    int mFont;                // 0x64
    TextFormat *mFormat;      // 0x68
    unsigned int mTextFlags;  // 0x6C: what setTextFormat and the like changed
    int field_0x70;           // 0x70
    unsigned int mFlag0 : 1;  // 0x74: it owns mCharacter (createTextField)
    unsigned int mFlag1 : 1;
    unsigned int mFlag2 : 1;
    unsigned int mMouseWheel : 1;
    unsigned int mFlags4 : 28;

    AptCharacterTextInst();          // 0x382320
    virtual ~AptCharacterTextInst(); // 0x3823F0

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }

    // Wii: the text is the variable's, which is made with the definition's text if there is none.
    void SetText(AptCIH *cih);    // 0x381CB8
    // Wii: the same for a variable that may have changed since.
    void UpdateText(AptCIH *cih); // 0x382068
};

#endif
