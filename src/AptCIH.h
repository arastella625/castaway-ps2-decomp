#ifndef APTCIH_H
#define APTCIH_H

#pragma interface

#include "AptValueGC.h"
#include "EAStringC.h"
#include "AptCharacterInst.h"
#include "AptRenderingContext.h"
#include "AptMath.h"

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
    AptProceduralProperty_XScale,
    AptProceduralProperty_YScale,
    AptProceduralProperty_Width,
    AptProceduralProperty_Height,
    AptProceduralProperty_Rotation,
    AptProceduralProperty_Alpha,
    AptProceduralProperty_Red, // what the Color object's setRGB sets
    AptProceduralProperty_Green,
    AptProceduralProperty_Blue,
    AptProceduralProperty_Visible
};

extern unsigned int gNullInput; // no key press

// Wii: AptCIH (AptCIH.cpp), a character instance: a placed movie clip, button or text field.
// PS2 vtable 0x4E34C0, stored by the destructor (0x389AD8); 0x64 bytes.
extern unsigned int gNullInput; // no key press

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
    int mFrame : 14;                  // bits 17-30: the parent's when it was placed, -1 for none
    unsigned int mFlag31 : 1;         // bit 31
    // The word at +0x5C, with the Wii's big-endian bit numbers read from the other end.
    unsigned int mZombieCount : 16;   // bits 0-15: Wii inc/decZombieCount
    // Wii getASChanged: script has moved or recoloured the clip, so the timeline's placements
    // no longer apply to it (AptDisplayList::ReplaceDisplyListItem).
    unsigned int mASChanged : 1;      // bit 16
    unsigned int mHasClass : 1;       // bit 17
    unsigned int mZombieState : 2;    // bits 18-19: Wii getZombieState
    unsigned int mVisible : 1;        // bit 20: 1 at construction
    unsigned int mIsInCtor : 1;       // bit 21: Wii IsInCtor
    unsigned int mFlags22 : 10;       // bits 22-31, not read yet
    float *mRotation;                 // 0x60: in degrees, made when a script sets it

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
        mFrame = -1;
        SetAllowDelayedDeletion(false);
        mRotation = 0;
        mVisible = 1;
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
    int isStaticTextInst() const
    {
        int result = 0;
        if (getVtblIndex() == 0x10 && !isUndefined())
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
    AptCharacterSpriteInstBase *getSpriteInstBase() const
    {
        return (AptCharacterSpriteInstBase *)mCharacterInst;
    }
    AptCharacterAnimationInst *getAnimationInst() const
    {
        return (AptCharacterAnimationInst *)mCharacterInst;
    }
    AptCharacterTextInst *getTextInst() const { return (AptCharacterTextInst *)mCharacterInst; }
    AptCharacterInst *getCharacterInst() const { return mCharacterInst; }
    AptCharacterShapeInst *getShapeInst() const { return (AptCharacterShapeInst *)mCharacterInst; }
    AptCharacterStaticTextInst *getStaticTextInst() const
    {
        return (AptCharacterStaticTextInst *)mCharacterInst;
    }
    AptCharacterMorphInst *getMorphInst() const { return (AptCharacterMorphInst *)mCharacterInst; }
    AptCharacterButtonInst *getButtonInst() const { return (AptCharacterButtonInst *)mCharacterInst; }
    bool IsInCtor() const { return mIsInCtor; }
    void SetInCtor(unsigned int inCtor) { mIsInCtor = inCtor; }
    unsigned int getZombieState() const { return mZombieState; }
    void setZombieState(int state) { mZombieState = state; }
    unsigned int getZombieCount() const { return mZombieCount; }
    unsigned int getASChanged() const { return mASChanged; }
    void setASChanged(int changed) { mASChanged = changed; }

    AptNativeHash *getNativeHash() const;
    AptCIH *getRootAnimation();
    void SetEventHandler(int events);
    int FindAndSetEvents(); // 0x38BDA8
    // Wii: makes a new clip an object of the class registered for its character, if any.
    void associateInstToClass(); // 0x38BEB8
    void RemoveEventHandler(int events);
    void incZombieCount() { mZombieCount++; }
    void decZombieCount(); // 0x38D120
    void _getBoundingRect(AptRenderingContext *context, AptRect *rect); // 0x38AFB8
    void getBoundingRect(AptRect *rect);                                 // 0x38B190
    // Inlined on PS2, before GetVectorLength's body, which it calls.
    static float GetCosAngle(const AptMatrix *matrix)
    {
        if (matrix->b == 0.0f && matrix->c == 0.0f)
            return 1.0f;
        return matrix->a / GetVectorLength(matrix);
    }
    // The name list has GetCosAngle here; the body is the Wii's GetVectorLength.
    static float GetVectorLength(const AptMatrix *matrix);               // 0x38D3D8
    // Wii Remove: AptDisplayList::removeObject calls it after unlinking the instance.
    void Remove();                                                       // 0x389BA8
    // Wii ClearCIH: AptDisplayList::clear calls it on each child it removes for good.
    void ClearCIH(bool runUnload);                                       // 0x389DB0
    void tick();                                                         // 0x38CE30
    // Wii: a text field makes its string before it is drawn.
    // Wii: has the game lay out the text field's text if it changed.
    void ensureStringAllocated(AptCIH *parent);                          // 0x38A518
    static int emptyAssetString; // 0x49E558: stands for the empty text's layout
    // Every caller passes 0 for the clip transform, and it is not read.
    void render(AptRenderingContext *context, AptMath::ClipTransform_t *clip,
                AptMaskRenderOperation operation);                       // 0x38A860
    void GetMovieclipInfo(AptMovieclipInformation *info);                // 0x38D158
    void gotoState(int state);                                           // 0x38C490
    float GetProceduralProperty(AptProceduralProperty property);         // 0x38B260
    void setProceduralProperty(AptProceduralProperty property, float value, bool changed); // 0x38B5F8
    void jumpToFrame(int frame);                                         // 0x38C578
    // Wii: whether the clip has an action, its prototype a handler, or it a handler for any of
    // the events.
    int HasEvent(int events); // 0x38C7D0
    // Queues the clip's handlers for the events; whether there were any.
    bool queueClipEvents(int events, unsigned int input = gNullInput, int first = true); // 0x38C890
};

#endif
