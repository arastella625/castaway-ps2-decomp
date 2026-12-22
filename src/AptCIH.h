#ifndef APTCIH_H
#define APTCIH_H

#pragma interface

#include "AptValueGC.h"
#include "EAStringC.h"
#include "AptCharacterInst.h"

// A character instance's pointer after it was freed; the Wii tests for it everywhere.
#define APT_FREED_CHARACTER_INST ((AptCharacterInst *)0xBAADF00D)

// Wii: AptRect, a bounding box: the corners' x and y. GetProceduralProperty takes the width
// as x2 - x1 and the height as y2 - y1.
struct AptRect {
    float x1; // 0x0
    float y1; // 0x4
    float x2; // 0x8
    float y2; // 0xC
};

// Wii: AptRenderingContext, the transform stacks drawing goes through. Only what callers use.
class AptRenderingContext {
public:
    void pushColourTransform();                    // 0x3A39C0
    void popColourTransform();                     // 0x3A3A18
    void appendColourTransform(AptCXForm *cxform); // 0x3A3A78
    void pushVertexMatrix();                       // 0x3A3BA0
    void popVertexMatrix();                        // 0x3A3BF0
    void appendVertexMatrix(AptMatrix *matrix);    // 0x3A3D68
};
// Wii: gpRenderingContext, the context bounding boxes are measured in.
extern AptRenderingContext *gpRenderingContext; // 0x52ABFC

// Wii: _aClipEvents, the clip events a sprite can have a handler child for: the event bit
// and the StringPool code of the handler's name. Six entries (FindAndSetEvents).
struct AptClipEvent {
    int mEvent; // 0x0
    int mName;  // 0x4
};
extern AptClipEvent _aClipEvents[6]; // 0x49E560

// Wii: AptProceduralProperty, the _x, _y and so on of a clip: 0 is _x, 1 is _y.
enum AptProceduralProperty { AptProceduralProperty_X, AptProceduralProperty_Y };

// Wii: AptCIH (AptCIH.cpp), a character instance: a placed movie clip, button or text field.
// PS2 vtable 0x4E34C0, stored by the destructor (0x389AD8); 0x64 bytes.
class AptCIH : public AptValueGC {
public:
    EAStringC mName;                  // 0x0C
    AptMatrix mMatrix;                // 0x10: identity at construction
    AptCXForm mColorTransform;        // 0x28: multipliers 1 and offsets 0 at construction
    AptCIH *mParent;                  // 0x48
    AptCharacterInst *mCharacterInst; // 0x4C: APT_FREED_CHARACTER_INST once freed
    // Its place in the parent's display list (AptDisplayListState::insert and remove).
    AptCIH *mPrev;                    // 0x50
    AptCIH *mNext;                    // 0x54
    // The word at +0x58: the depth in the parent's display list, signed (removeClonedObject
    // reads it with sll 15, sra 15; the Wii with srawi 15), then 14 bits the Wii constructor
    // sets to all ones.
    int mDepth : 17;                  // bits 0-16, -1 at construction
    unsigned int mFlags17 : 14;       // bits 17-30, 0x3FFF at construction
    unsigned int mFlag31 : 1;         // bit 31
    // The word at +0x5C, with the Wii's big-endian bit numbers read from the other end.
    unsigned int mZombieCount : 16;   // bits 0-15: Wii inc/decZombieCount
    // Wii getASChanged: script has moved or recoloured the clip, so the timeline's placements
    // no longer apply to it (AptDisplayList::ReplaceDisplyListItem).
    unsigned int mASChanged : 1;      // bit 16
    unsigned int mHasClass : 1;       // bit 17
    unsigned int mZombieState : 2;    // bits 18-19: Wii getZombieState
    unsigned int mFlag20 : 1;         // bit 20: 1 at construction
    unsigned int mIsInCtor : 1;       // bit 21: Wii IsInCtor
    unsigned int mFlags22 : 10;       // bits 22-31, not read yet
    void *field_0x60;                 // 0x60: a four-byte block from the non-GC pool

    // A function of its own on Wii; inlined on PS2, where it chains to AptValue(type, CIH_ONLY).
    AptCIH(AptVirtualFunctionTable_Indices type, AptCharacterInst *inst, AptCIH *parent)
        : AptValueGC(type, kCIHOnly)
    {
        mCharacterInst = inst;
        mMatrix.a = 1.0f;
        mMatrix.b = 0.0f;
        mMatrix.c = 0.0f;
        mMatrix.d = 1.0f;
        mMatrix.tx = 0.0f;
        mMatrix.ty = 0.0f;
        mColorTransform.mMul[0] = 1.0f;
        mColorTransform.mMul[1] = 1.0f;
        mColorTransform.mMul[2] = 1.0f;
        mColorTransform.mMul[3] = 1.0f;
        mColorTransform.mAdd[0] = 0.0f;
        mColorTransform.mAdd[1] = 0.0f;
        mColorTransform.mAdd[2] = 0.0f;
        mColorTransform.mAdd[3] = 0.0f;
        mParent = parent;
        if (parent)
            parent->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "AptCIH.h", 0x63);
        mASChanged = 0;
        mHasClass = 0;
        mZombieState = 0;
        mZombieCount = 0;
        setGCRoot(1);
        mFlags17 = 0x3fff;
        SetAllowDelayedDeletion(false);
        field_0x60 = 0;
        mFlag20 = 1;
        mIsInCtor = 0;
    }

    virtual void Release(const char *function, const char *file, int line);
    virtual AptNativeHash *GetNativeHashVirtual();
    virtual int ContainsNativeHashVirtual() const;
    virtual int getHasClass() const;
    virtual void setHasClass(int hasClass);
    virtual AptValue *objectMemberLookup(AptValue *context, const EAStringC *name) const;
    virtual int objectMemberSet(AptValue *context, const EAStringC *name, AptValue *value);
    virtual void PreDestroy();
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptCIH();

    // The Wii keeps these out of line; the game inlines them and calls getVtblIndex and
    // isUndefined, whose bodies come later (_Apt.h).
    int isLevelInst() const
    {
        int result = 0;
        if (getVtblIndex() == 0x13 && !isUndefined())
            result = 1;
        return result;
    }
    int isAnimationInst(bool evenIfUndefined) const
    {
        int result = 0;
        if (getVtblIndex() == 0x12 && (evenIfUndefined || !isUndefined()))
            result = 1;
        return result;
    }
    int isSpriteInst(bool evenIfUndefined) const
    {
        int result = 0;
        if (getVtblIndex() == 0xd && (evenIfUndefined || !isUndefined()))
            result = 1;
        return result;
    }
    int isButtonInst(bool evenIfUndefined) const
    {
        int result = 0;
        if (getVtblIndex() == 0xe && (evenIfUndefined || !isUndefined()))
            result = 1;
        return result;
    }
    int isTextInst() const
    {
        int result = 0;
        if (getVtblIndex() == 0xf && !isUndefined())
            result = 1;
        return result;
    }
    int isSpriteInstBase(bool evenIfUndefined) const
    {
        int result = 0;
        if (isSpriteInst(evenIfUndefined) || isAnimationInst(evenIfUndefined))
            result = 1;
        return result;
    }
    AptSpriteInstBase *getSpriteInstBase() const { return (AptSpriteInstBase *)mCharacterInst; }
    AptSpriteInst *getSpriteInst() const { return (AptSpriteInst *)mCharacterInst; }
    AptAnimationInst *getAnimationInst() const { return (AptAnimationInst *)mCharacterInst; }
    AptTextInst *getTextInst() const { return (AptTextInst *)mCharacterInst; }
    AptCharacterInst *getCharacterInst() const { return mCharacterInst; }
    AptButtonInst *getButtonInst() const { return (AptButtonInst *)mCharacterInst; }
    unsigned int getZombieState() const { return mZombieState; }
    unsigned int getASChanged() const { return mASChanged; }

    AptNativeHash *getNativeHash() const;
    AptCIH *getRootAnimation();
    void SetEventHandler(int events);
    int FindAndSetEvents(); // 0x38BDA8
    void RemoveEventHandler(int events);
    void decZombieCount(); // 0x38D120
    void _getBoundingRect(AptRenderingContext *context, AptRect *rect); // 0x38AFB8
    void getBoundingRect(AptRect *rect);                                 // 0x38B190
    // The name list has GetCosAngle here; the body is the Wii's GetVectorLength.
    static float GetVectorLength(const AptMatrix *matrix);               // 0x38D3D8
    // Wii Remove: AptDisplayList::removeObject calls it after unlinking the instance.
    void Remove();                                                       // 0x389BA8
    // Wii ClearCIH: AptDisplayList::clear calls it on each child it removes for good.
    void ClearCIH(bool keepName);                                        // 0x389DB0
    void tick();                                                         // 0x38CE30
    // Wii: a text field makes its string before it is drawn.
    void ensureStringAllocated(AptCIH *parent);                          // 0x38A518
    // Wii: the second argument is an AptMath::ClipTransform_t; every caller here passes 0.
    void render(AptRenderingContext *context, void *clip, AptMaskRenderOperation operation); // 0x38A860
    void GetMovieclipInfo(AptMovieclipInformation *info);                // 0x38D158
    void gotoState(int state);                                           // 0x38C490
    void setProceduralProperty(AptProceduralProperty property, float value, bool b); // 0x38B5F8
    void jumpToFrame(int frame);                                         // 0x38C578
    // Wii: whether the clip has an action, its prototype a handler, or it a handler for any of
    // the events.
    int HasEvent(int events); // 0x38C7D0
};

#endif
