#ifndef APTCHARACTERINST_H
#define APTCHARACTERINST_H

#include "common/types.h"

class AptNativeHash;
class AptValue;
class EAStringC;
class AptCIH;
class AptCharacter;
class AptEventActionSet;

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

    static AptValue *objectMemberLookup(AptValue *context, const EAStringC *name); // 0x386160
    static int objectMemberSet(AptValue *context, const EAStringC *name, AptValue *value); // 0x384FF0
};

// Wii: AptDisplayListState, the children a sprite shows in one frame.
class AptDisplayListState {
public:
    void RegisterReferences(const AptValue *owner) const; // 0x392970
};

// Wii: AptDisplayList, a sprite's timeline of display list states.
class AptDisplayList {
public:
    AptDisplayListState *getState(); // 0x394EB8
    void removeClonedObject(AptCIH *cih); // 0x394538
    void clear(bool keepPersistent);  // 0x394D48
    void placeObject(AptCIH *parent, int depth, AptCharacter *character, const EAStringC *name,
                     AptCIH *owner, int flags, int clipDepth, AptCXForm *cxform,
                     AptMatrix *matrix, AptEventActionSet *actions, float ratio,
                     AptValue *initObject); // 0x393C88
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

// Wii: AptCharacterButtonRecord, one entry of a button's record table, 0x44 bytes on both
// builds (AptCIH::gotoState steps through it).
struct AptButtonRecord {
    int mStates;              // 0x00  the AptCharacterButtonRecordState bits it shows in
    AptCharacter *mCharacter; // 0x04
    int field_0x8;            // 0x08
    AptMatrix mMatrix;        // 0x0C
    AptCXForm mCXForm;        // 0x24
};

// Wii: AptCharacter, the definition an instance is made from. Only a button's records are
// placed.
class AptCharacter {
public:
    u8 pad_0x0[0x2C];
    int mButtonRecordCount;          // 0x2C
    AptButtonRecord *mButtonRecords; // 0x30
};

// Wii: AptCharacterButtonInst, a button's instance: its state and what it shows in it.
class AptButtonInst : public AptCharacterInst {
public:
    int mState;                  // 0x18
    AptDisplayList mDisplayList; // 0x1C
};

#endif