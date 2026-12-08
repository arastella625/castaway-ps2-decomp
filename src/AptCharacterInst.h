#ifndef APTCHARACTERINST_H
#define APTCHARACTERINST_H

#include "common/types.h"

class AptNativeHash;
class AptValue;
class EAStringC;

// Wii: AptCharacterInst (AptCharacter.cpp), what a placed character holds: its members. On
// PS2 the vptr comes after the 0x14 bytes of fields, so it is at +0x14 (Wii +0xC). Only what
// callers use is declared.
class AptCharacterInst {
public:
    int field_0x0;               // 0x00: the Wii constructor stores -1
    int field_0x4;               // 0x04
    int field_0x8;               // 0x08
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
};

// Wii: AptSpriteInstBase, the character instance of a sprite or movie clip: what
// AptCIH::getSpriteInstBase returns for those kinds.
class AptSpriteInstBase : public AptCharacterInst {
public:
    u8 pad_0x18[0x4];
    // The clip events this sprite has actions for, in the low 24 bits (the Wii's top 24).
    int mClipActions : 24;       // 0x1C
    int mFlags0x1c : 8;
    u8 pad_0x20[0x4];
    AptDisplayList mDisplayList; // 0x24

    // Wii: AptCharacterSpriteInstBase::HasClipAction, out of line there.
    int HasClipAction(int events) const { return mClipActions & events; }
};

#endif