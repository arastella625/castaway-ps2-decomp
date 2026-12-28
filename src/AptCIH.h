#ifndef APTCIH_H
#define APTCIH_H

#pragma interface

#include "AptValueGC.h"
#include "EAStringC.h"
#include "AptCharacterInst.h"
#include "AptRenderingContext.h"

// A character instance's pointer after it was freed; the Wii tests for it everywhere.
#define APT_FREED_CHARACTER_INST ((AptCharacterInst *)0xBAADF00D)

// Wii: _aClipEvents, the clip events a sprite can have a handler child for: the event bit
// and the StringPool code of the handler's name. Six entries (FindAndSetEvents).
struct AptClipEvent {
    int mEvent; // 0x0
    int mName;  // 0x4
};
extern AptClipEvent _aClipEvents[6]; // 0x49E560

// Wii: AptProceduralProperty, the _x, _y and so on of a clip: 0 is _x, 1 is _y.
enum AptProceduralProperty {
    AptProceduralProperty_X,
    AptProceduralProperty_Y,
    AptProceduralProperty_Red = 8, // what the Color object's setRGB sets
    AptProceduralProperty_Green,
    AptProceduralProperty_Blue
};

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
    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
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
    int isShapeInst() const
    {
        int result = 0;
        if (getVtblIndex() == 0xc && !isUndefined())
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
    int isMorphInst() const
    {
        int result = 0;
        if (getVtblIndex() == 0x11 && !isUndefined())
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
    AptCharacterSpriteInstBase *getSpriteInstBase() const { return (AptCharacterSpriteInstBase *)mCharacterInst; }
    AptCharacterAnimationInst *getAnimationInst() const { return (AptCharacterAnimationInst *)mCharacterInst; }
    AptCharacterTextInst *getTextInst() const { return (AptCharacterTextInst *)mCharacterInst; }
    AptCharacterInst *getCharacterInst() const { return mCharacterInst; }
    AptCharacterMorphInst *getMorphInst() const { return (AptCharacterMorphInst *)mCharacterInst; }
    AptCharacterButtonInst *getButtonInst() const { return (AptCharacterButtonInst *)mCharacterInst; }
    bool IsInCtor() const { return mIsInCtor; }
    unsigned int getZombieState() const { return mZombieState; }
    void setZombieState(int state) { mZombieState = state; }
    unsigned int getZombieCount() const { return mZombieCount; }
    unsigned int getASChanged() const { return mASChanged; }
    void setASChanged(int changed) { mASChanged = changed; }

    AptNativeHash *getNativeHash() const;
    AptCIH *getRootAnimation();
    void SetEventHandler(int events);
    int FindAndSetEvents(); // 0x38BDA8
    void RemoveEventHandler(int events);
    void incZombieCount() { mZombieCount++; }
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
    // Wii: has the game lay out the text field's text if it changed.
    void ensureStringAllocated(AptCIH *parent);                          // 0x38A518
    static int emptyAssetString; // 0x49E558: stands for the empty text's layout
    // Wii: the second argument is an AptMath::ClipTransform_t; every caller here passes 0.
    void render(AptRenderingContext *context, void *clip, AptMaskRenderOperation operation); // 0x38A860
    void GetMovieclipInfo(AptMovieclipInformation *info);                // 0x38D158
    void gotoState(int state);                                           // 0x38C490
    float GetProceduralProperty(AptProceduralProperty property);         // 0x38B260
    void setProceduralProperty(AptProceduralProperty property, float value, bool b); // 0x38B5F8
    void jumpToFrame(int frame);                                         // 0x38C578
    // Wii: whether the clip has an action, its prototype a handler, or it a handler for any of
    // the events.
    int HasEvent(int events); // 0x38C7D0
    // Queues the clip's handlers for the events; whether there were any.
    int queueClipEvents(int events, unsigned int input, unsigned int first); // 0x38C890
};

#endif
