#define APTANIMATION_DEFER_INLINES
#include "AptCIH.h"
#include "AptTextFormat.h"
#include "Apt.h"
#include "AptNativeHash.h"
#include "_Apt.h"
#include "StringPool.h"
#include "AptAnimation.h"
#include "AptActionInterpreter.h"
#include "AptLinker.h"
#include "AptGlobal.h"
#include "AptRenderingContext.h"
#include "AptString.h"
#include "AptScriptFunctionByteCodeBlock.h"

// After the class, so that the pool's own inline functions call the copy at 0x38D358 and this
// file's direct calls are inlined.
inline AptActionQueueC *AptAnimationPoolData::GetActionPool()
{
    return mActionQueue;
}

#define APTCIH_CPP APT_SOURCE_DIR "AptCIH.cpp"
// First in the file: how many strings come before it decides which register holds which of its
// two string addresses.
// Takes the instance out of the movie: its load, its focus, its queued actions and its place
// among the buttons.
void AptCIH::Remove()
{
    gpLinker->CancelLoad(this);
    if (gpPool->mFocusButton == this) {
        gpPool->mFocusButton->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x7a);
        gpPool->mFocusButton = 0;
    }
    if (gAptActionInterpreter.mShuttingDown)
        ClearCIH(false);
    else
        ClearCIH(true);
    gpPool->GetActionPool()->RemoveActionFor(this);
    gpPool->removeFromBIL(this);
    if (getRefCount() > 1) {
        AptDisplayListState::remove(this);
        if (getZombieState() == 0)
            setIsDefined(false);
    }
    Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x97);
}

void AptCIH::PreDestroy()
{
    if (mCharacterInst && mCharacterInst != APT_FREED_CHARACTER_INST)
        mCharacterInst->PreDestroy();
    // The Wii then calls AptValue::PreDestroy, which is empty; the game has no call, so it was
    // inline there (its out-of-line copy is matched in AptValue.cpp).
}

void AptCIH::DestroyGCPointers()
{
    if (mCharacterInst && mCharacterInst != APT_FREED_CHARACTER_INST)
        mCharacterInst->DestroyGCPointers();
    if (mParent)
        mParent->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0xd0);
    mParent = 0;
    // AptValue::DestroyGCPointers, empty and inlined, as in PreDestroy.
}

// A level's root clip has no members of its own; a freed character has none either.
AptNativeHash *AptCIH::getNativeHash() const
{
    if (isLevelInst())
        return 0;
    if (mCharacterInst && mCharacterInst != APT_FREED_CHARACTER_INST)
        return mCharacterInst->GetNativeHash();
    return 0;
}

AptNativeHash *AptCIH::GetNativeHashVirtual()
{
    return getNativeHash();
}

int AptCIH::ContainsNativeHashVirtual() const
{
    return getNativeHash() != 0;
}

AptValue *AptCIH::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    return AptCharacterInst::objectMemberLookup(context, name);
}

int AptCIH::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    return AptCharacterInst::objectMemberSet(context, name, value);
}

// A zombie clip (removed but still referenced) keeps its last reference.
void AptCIH::Release(const char *function, const char *file, int line)
{
    unsigned int count = getRefCount();
    if (getZombieState() != 1 || count != 1)
        AptValue::Release(function, file, line);
}

// The nearest enclosing movie clip, or the level.
AptCIH *AptCIH::getRootAnimation()
{
    AptCIH *cih = this;
    while (!cih->isAnimationInst(false) && !cih->isLevelInst())
        cih = cih->mParent;
    return cih;
}

void AptCIH::decZombieCount()
{
    if (--mZombieCount == 0)
        AptUpdateZombieVector(false);
}

void AptCIH::GetMovieclipInfo(AptMovieclipInformation *info)
{
    switch (getVtblIndex()) {
    case 0xc:
        info->mShapes++;
        break;
    case 0xd:
        info->mSprites++;
        break;
    case 0xe:
        info->mButtons++;
        getButtonInst()->mDisplayList.getState()->GetMovieclipInfo(info);
        break;
    case 0xf:
        info->mTexts++;
        break;
    case 0x10:
        info->mStaticTexts++;
        break;
    case 0x11:
        info->mMorphs++;
        break;
    case 0x12:
        info->mAnimations++;
        break;
    }
    if (isSpriteInstBase(false))
        getSpriteInstBase()->mDisplayList.getState()->GetMovieclipInfo(info);
}

void AptCIH::setHasClass(int hasClass)
{
    mHasClass = hasClass != 0;
}

int AptCIH::getHasClass() const
{
    return mHasClass;
}

void AptCIH::RegisterReferences() const
{
    AptNativeHash *hash = getNativeHash();
    if (mParent)
        sReferenceRegistrationCb(this, mParent, "Parent");
    if (hash)
        hash->RegisterReferences(this);
    if (isSpriteInstBase(false)) {
        AptCharacterSpriteInstBase *sprite = getSpriteInstBase();
        if (sprite)
            sprite->mDisplayList.getState()->RegisterReferences(this);
    }
}

void AptCIH::SetEventHandler(int events)
{
    GetNativeHashVirtual()->SetEventHandler(events);
}

void AptCIH::RemoveEventHandler(int events)
{
    GetNativeHashVirtual()->RemoveEventHandler(events);
}
// Wii: the box starts inside out, so anything _getBoundingRect adds replaces it; if nothing
// did, the box is empty at the origin.
void AptCIH::getBoundingRect(AptRect *rect)
{
    rect->x1 = 1e9f;
    rect->x2 = -1e9f;
    rect->y2 = -1e9f;
    rect->y1 = 1e9f;
    _getBoundingRect(gpRenderingContext, rect);
    if (rect->x1 == 1e9f && rect->x2 == -1e9f && rect->y2 == -1e9f && rect->y1 == 1e9f) {
        rect->x1 = 0.0f;
        rect->x2 = 0.0f;
        rect->y2 = 0.0f;
        rect->y1 = 0.0f;
    }
}

int AptCIH::HasEvent(int events)
{
    AptNativeHash *hash = GetNativeHashVirtual();
    int result = 0;
    if (getSpriteInstBase()->HasClipAction(events)
        || (hash->Get__Proto__() && hash->Get__Proto__()->GetNativeHashVirtual()->HasEventHandler(events))
        || hash->HasEventHandler(events))
        result = 1;
    return result;
}
// The game's square root is a bare sqrt.s. GCC's own sqrtf builtin adds a NaN test and a
// fallback call to sqrtf, so the original must have used inline assembly like this.
static inline float AptSqrt(float x)
{
    float result;
    __asm__("sqrt.s %0,%1" : "=f"(result) : "f"(x));
    return result;
}

// Wii: the length of the matrix's first column. With b and c both zero it returns a as it
// is, sign and all.
float AptCIH::GetVectorLength(const AptMatrix *matrix)
{
    if (matrix->b == 0.0f && matrix->c == 0.0f)
        return matrix->a;
    return AptSqrt(matrix->a * matrix->a + matrix->b * matrix->b);
}

// Draws the clip. A sprite with a variable of the name in string 0x12 is one the game draws.
void AptCIH::render(AptRenderingContext *context, AptMath::ClipTransform_t *,
                    AptMaskRenderOperation operation)
{
    if (GetProceduralProperty(AptProceduralProperty_Visible) == 0.0f)
        return;
    if (isSpriteInstBase(false)) {
        AptCharacterSpriteInstBase *inst = getSpriteInstBase();
        if (inst->mCustomRender == 0) {
            AptValue *control =
                inst->GetNativeHash() ? inst->GetNativeHash()->Lookup(StringPool::GetString(0x12)) : 0;
            if (control)
                inst->mCustomRender = 1;
            else
                inst->mCustomRender = 2;
        }
        if (inst->mCustomRender == 1) {
            AptValue *control =
                inst->GetNativeHash() ? inst->GetNativeHash()->Lookup(StringPool::GetString(0x12)) : 0;
            AptCIH *shape = inst->mDisplayList.mState->mHead->mNext;
            AptValue *variables =
                gAptActionInterpreter.getVariable(this, 0, StringPool::GetString(0x10), 1, 1, 0);
            variables->AddRef(__PRETTY_FUNCTION__, APTCIH_CPP, 0x367);
            EAStringC settings;
            if (!gAptFuncs.mCustomRenderWantsSettings ||
                gAptFuncs.mCustomRenderWantsSettings(shape->getShapeInst()->mCharacter->mShape.mShape) == 1)
                settings = urlEncodeCustomRender();
            gAptFuncs.mCustomRender(control->c_string()->GetInternalString()->c_str(),
                                    variables->c_string()->GetInternalString()->c_str(),
                                    shape->getShapeInst()->mCharacter->mShape.mShape, settings.c_str());
            variables->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x371);
        } else {
            inst->mDisplayList.render(context, operation);
        }
    } else if (isButtonInst(false)) {
        AptMatrix matrix;
        context->getVertexMatrix(&matrix);
        gpPool->appendButtonToBIL(this, &matrix);
        getButtonInst()->mDisplayList.render(context, operation);
    } else if (isTextInst()) {
        AptCharacterTextInst *inst = getTextInst();
        if (inst->mString && inst->mString != &emptyAssetString)
            gAptFuncs.mDrawString(inst->mString, operation);
    } else if (isStaticTextInst()) {
        AptCharacterStaticTextInst *inst = getStaticTextInst();
        context->pushVertexMatrix();
        context->appendVertexMatrix(&inst->mCharacter->mStaticText.mMatrix);
        AptMatrix matrix = gIdentityMatrix;
        float x = -1e8f;
        float y = -1e8f;
        float advance = 0.0f;
        for (int i = 0; i < inst->mCharacter->mStaticText.mRecordCount; i++) {
            context->pushColourTransform();
            context->appendColourTransform(&inst->mCharacter->mStaticText.mRecords[i].mCXForm);
            AptCharacter *font = inst->mCharacter->mOwner->mAnimation
                                     .mCharacters[inst->mCharacter->mStaticText.mRecords[i].mFont];
            // A run that starts where the last one did goes on after it.
            if (x != inst->mCharacter->mStaticText.mRecords[i].mX ||
                y != inst->mCharacter->mStaticText.mRecords[i].mY)
                advance = 0.0f;
            x = inst->mCharacter->mStaticText.mRecords[i].mX;
            y = inst->mCharacter->mStaticText.mRecords[i].mY;
            float scale = inst->mCharacter->mStaticText.mRecords[i].mScale;
            for (int j = 0; j < inst->mCharacter->mStaticText.mRecords[i].mGlyphCount; j++) {
                matrix.tx = x + advance;
                matrix.ty = y;
                matrix.a = scale;
                matrix.d = scale;
                AptStaticTextGlyph *glyph = &inst->mCharacter->mStaticText.mRecords[i].mGlyphs[j];
                font->mFont.mGlyphs[glyph->mGlyph]->render(context, operation, &matrix);
                advance += glyph->mAdvance * 0.05f;
            }
            context->popColourTransform();
        }
        context->popVertexMatrix();
    } else if (isMorphInst()) {
        AptCharacterMorphInst *inst = getMorphInst();
        context->pushColourTransform();
        context->mCXForm.mMul[0] = 1.0f - inst->mRatio;
        gAptFuncs.mSetColourTransform(&context->mCXForm);
        inst->mCharacter->mMorph.mStart->render(context, operation, 0);
        context->mCXForm.mMul[0] = inst->mRatio;
        gAptFuncs.mSetColourTransform(&context->mCXForm);
        inst->mCharacter->mMorph.mEnd->render(context, operation, 0);
        context->popColourTransform();
    } else if (isShapeInst()) {
        getShapeInst()->mCharacter->render(context, operation, 0);
    }
}

// A movie exports a character by name, and Object.registerClass gives the name a class: the
// clip gets the class's prototype, and its constructor runs on the clip.
void AptCIH::associateInstToClass()
{
    AptCharacterInst *inst = getCharacterInst();
    if ((isSpriteInst(false) || isAnimationInst(false)) && !getSpriteInstBase()->mOwnsCharacter) {
        AptCharacter *character = inst->mCharacter;
        AptCharacterAnimation *movie = &character->mOwner->mAnimation;
        AptPrototype *prototype = new AptPrototype;
        inst->GetNativeHash()->SetPrototype(prototype);
        AptValue *movieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(0x5e));
        AptValue *proto = movieClip->GetNativeHashVirtual()->GetPrototype();
        inst->GetNativeHash()->Set__Proto__(proto);
        int wantsInput = 0;
        if (movie->mExportCount > 0)
        for (int i = 0; i < movie->mExportCount; i++) {
            if (character == movie->mCharacters[movie->mExports[i].mCharacter]) {
                AptValue *registered = 0;
                if (gpObjRegistrationHash) {
                    EAStringC name(movie->mExports[i].mName);
                    registered = gpObjRegistrationHash->Lookup(&name);
                }
                if (registered && registered->getIsDefined()) {
                    AptValue *classPrototype = registered->GetNativeHashVirtual()->GetPrototype();
                    if (classPrototype && classPrototype->getIsDefined())
                        inst->GetNativeHash()->Set__Proto__(classPrototype);
                    AptScriptFunctionBase *constructor = registered->c_scriptfunction();
                    tick();
                    setHasClass(1);
                    AptActionSetup setup;
                    void *base = gAptActionInterpreter.PrepareForExecution(&setup);
                    gAptActionInterpreter.mThisStack.push(this);
                    SetInCtor(1);
                    gAptActionInterpreter.callFunction(this, constructor, 0);
                    SetInCtor(0);
                    gAptActionInterpreter.mThisStack.pop();
                    gAptActionInterpreter.stackPop();
                    gAptActionInterpreter.CleanupAfterExecution(base, &setup);
                    wantsInput = FindAndSetEvents();
                }
                break;
            }
        }
        if (wantsInput) {
            if (!gpPool->mInputSet.has(this))
                gpPool->mInputSet.add(this);
        }
    }
}

// Wii: a button changing state empties its display list and places every record that shows
// in the new state, with the record's index as its depth.
void AptCIH::gotoState(int state)
{
    AptCharacterButtonInst *button = getButtonInst();
    if (state != button->mState) {
        button->mState = state;
        button->mDisplayList.clear(0);
        for (int i = 0; i < button->mCharacter->mButton.mRecordCount; i++) {
            AptButtonRecord *records = button->mCharacter->mButton.mRecords;
            if (records[i].mStates & button->mState)
                button->mDisplayList.placeObject(0, i, records[i].mCharacter, 0, this, 0, -1,
                                                 &records[i].mCXForm, &records[i].mMatrix, 0, 0.0f, 0);
        }
    }
}
// Wii: for each clip event with no handler yet, look for a child named after it; a child
// found sets the handler bit. Returns whether any of the events in 0x200C0 was found.
int AptCIH::FindAndSetEvents()
{
    int found = 0;
    AptNativeHash *hash = GetNativeHashVirtual();
    for (int i = 0; i < 6; i++) {
        if (!hash->HasEventHandler(_aClipEvents[i].mEvent) && (_aClipEvents[i].mEvent & 0x201C7)) {
            if (findChild(StringPool::GetString(_aClipEvents[i].mName), 0)) {
                hash->SetEventHandler(_aClipEvents[i].mEvent);
                if (_aClipEvents[i].mEvent & 0x200C0)
                    found = 1;
            }
        }
    }
    return found;
}


void AptCIH::_getBoundingRect(AptRenderingContext *context, AptRect *rect)
{
    if (isLevelInst())
        return;
    AptCharacterInst *inst = getCharacterInst();
    context->pushVertexMatrix();
    context->appendVertexMatrix(&mMatrix);
    if (isSpriteInstBase(false))
        getSpriteInstBase()->mDisplayList._getBoundingRect(context, rect);
    else if (isButtonInst(false))
        getButtonInst()->mDisplayList._getBoundingRect(context, rect);
    else if (isTextInst())
        context->expandBoundingRect(rect, (AptRect *)&getTextInst()->mX1);
    else if (!isMorphInst())
        inst->mCharacter->_getBoundingRect(context, rect, 0);
    context->popVertexMatrix();
}

// One frame on runs that frame's controls. Anything else works out what the frames between
// would have placed (from the start, when going back) and merges that into the display list.
void AptCIH::jumpToFrame(int frame)
{
    AptCharacterSpriteInstBase *inst = getSpriteInstBase();
    if (frame < 0 || frame >= inst->mCharacter->mMovie.mFrameCount)
        return;
    if (frame == inst->mCurrentFrame)
        return;
    if (frame == inst->mCurrentFrame + 1) {
        inst->mCurrentFrame = frame;
        inst->mCharacter->mMovie.doFrameControls(&inst->mDisplayList, this, frame);
    } else {
        AptNativeHash *hash = inst->mNativeHash;
        AptPseudoDisplayList *list = new AptPseudoDisplayList(this);
        bool forward = inst->mCurrentFrame < frame;
        inst->mCurrentFrame = forward ? inst->mCurrentFrame : 0;
        for (; inst->mCurrentFrame <= frame && inst->mCurrentFrame < inst->mCharacter->mMovie.mFrameCount; inst->mCurrentFrame++)
            inst->mCharacter->mMovie.DoTemporaryFrameControls(list, inst->mCurrentFrame);
        inst->mCurrentFrame = frame;
        inst->mDisplayList.mergeState(list, hash, forward);
        delete list;
    }
    inst->field_0x28 = inst->mCurrentFrame;
    inst->mCharacter->mMovie.queueFrameActions(this, inst->mCurrentFrame);
}

// The handlers its placement gave it first: load, unload and initialize run at once, the
// others are queued. Then, if first is set, the clip's own member for the first event of the
// table that events has.
bool AptCIH::queueClipEvents(int events, unsigned int input, int first)
{
    if (isTextInst())
        return 0;
    AptCharacterSpriteInstBase *inst = getSpriteInstBase();
    if (!HasEvent(events))
        return 0;
    bool queued = false;
    if (inst->mActions) {
        for (int i = 0; i < inst->mActions->mCount; i++) {
            if (inst->mActions->mActions[i].mEvents & events) {
                switch (events) {
                case 2:
                    gpPool->addActionFront((AptActionBlock *)&inst->mActions->mActions[i].mStream, this,
                                           gNullInput);
                    queued = true;
                    break;
                case 0x20000:
                    if (inst->mActions->mActions[i].mKey == (int)(input >> 17)) {
                        gpPool->addActionFront((AptActionBlock *)&inst->mActions->mActions[i].mStream, this,
                                               input);
                        queued = true;
                    }
                    break;
                case 4:
                case 0x200:
                case 0x40000: {
                    const EAStringC *name = StringPool::GetString(events == 0x200 ? 0x6b : 0x75);
                    AptValue *function = new AptScriptFunctionByteCodeBlock(
                        inst->mActions->mActions[i].mStream, -1, gAptActionInterpreter.mConstants,
                        name->GetBuffer(), this, 0);
                    AptActionSetup setup;
                    void *base = gAptActionInterpreter.PrepareForExecution(&setup);
                    gAptActionInterpreter.mContexts.push(this);
                    function->AddRef(__PRETTY_FUNCTION__, APTCIH_CPP, 0x7d1);
                    gAptActionInterpreter.callFunction(this, function, 0);
                    function->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x7d4);
                    gAptActionInterpreter.mContexts.pop();
                    gAptActionInterpreter.CleanupAfterExecution(base, &setup);
                    queued = true;
                    break;
                }
                default:
                    gpPool->addActionBack((AptActionBlock *)&inst->mActions->mActions[i].mStream, this,
                                          input);
                    queued = true;
                    break;
                }
            }
        }
    }
    if (!first)
        return queued;
    int event = 0;
    for (int i = 0; i < 6; i++) {
        if (_aClipEvents[i].mEvent & events) {
            event = i;
            break;
        }
    }
    AptValue *handler = GetNativeHashVirtual()->Lookup(StringPool::GetString(_aClipEvents[event].mName));
    if (handler) {
        if (_aClipEvents[event].mEvent == 0x4000 || _aClipEvents[event].mEvent == 0x2000)
            gpPool->addFunctionBack(this, handler, 0, input);
        else
            gpPool->addFunctionFront(this, handler, 0, input);
        queued = true;
    } else {
        handler = findChild(StringPool::GetString(_aClipEvents[event].mName), 0);
        if (handler && handler->getIsDefined()) {
            if (handler->c_scriptfunction()->mCIH != this) {
                handler = handler->c_scriptfunction()->Duplicate(this);
                handler->setGCRoot(1);
            }
            if (_aClipEvents[event].mEvent == 0x4000 || _aClipEvents[event].mEvent == 0x2000 ||
                _aClipEvents[event].mEvent == 1)
                gpPool->addFunctionBack(this, handler, 0, input);
            else
                gpPool->addFunctionFront(this, handler, 0, input);
            queued = true;
        }
    }
    return queued;
}

// Moves the clip on by a frame, then its children. The clip's first tick also runs its load
// handlers (event 1), later ones enterFrame (2); a whole movie runs both.
void AptCIH::tick()
{
    if (isSpriteInstBase(false)) {
        AptCharacterSpriteInstBase *inst = getSpriteInstBase();
        inst->field_0x28 = 0;
        if (inst->mPlaying) {
            if (inst->mOwnsCharacter == 1)
                inst->mCurrentFrame = 0;
            else
                inst->mCurrentFrame++;
            if (inst->mCurrentFrame == 1 && inst->mCharacter->mMovie.mFrameCount == 1) {
                inst->mCurrentFrame = 0;
            } else if (inst->mCurrentFrame == inst->mCharacter->mMovie.mFrameCount) {
                jumpToFrame(0);
            } else {
                if (inst->mPlaying)
                    inst->mCharacter->mMovie.doFrameControls(&inst->mDisplayList, this, inst->mCurrentFrame);
                if (inst->mPlaying) {
                    inst->field_0x28 = -inst->mCurrentFrame;
                    inst->mCharacter->mMovie.queueFrameActions(this, inst->mCurrentFrame);
                    inst->field_0x28 = inst->mCurrentFrame;
                }
            }
        }
        if (!inst->mFlag24 || isAnimationInst(false)) {
            if (HasEvent(2))
                queueClipEvents(2);
        }
        if (inst->mFlag24) {
            queueClipEvents(1);
            inst->mFlag24 = 0;
        }
        inst->mDisplayList.tick();
    } else if (isButtonInst(false)) {
        getButtonInst()->mDisplayList.tick();
    }
}

// Takes the clip out of everything that points at it and frees its character's instance. A
// sprite's onUnload handlers run first if runUnload is set.
void AptCIH::ClearCIH(bool runUnload)
{
    if (getZombieState() == 1 || isUndefined())
        return;
    gpPool->mButtonSet.remove(this);
    gpPool->mInputSet.remove(this);
    if (gpPool->field_0x58 == this)
        gpPool->field_0x58 = gpUndefinedValue;
    if (gpPool->field_0x5C == this)
        gpPool->field_0x5C = gpUndefinedValue;
    gpPool->mKeyListeners.remove(this);
    gpPool->removeFromBIL(this);
    for (int i = 0; i < gpPool->mPlacedCount; i++) {
        if (gpPool->mPlaced[i] == this) {
            gpPool->mPlaced[i]->Release(__PRETTY_FUNCTION__, APTCIH_CPP, 0x116);
            gpPool->mPlaced[i] = gpPool->mPlaced[gpPool->mPlacedCount - 1];
            gpPool->mPlacedCount--;
        }
    }
    if (isAnimationInst(false))
        gpPool->removeTimerFunctions(this);
    if (mCharacterInst) {
        if (runUnload == true && isSpriteInst(false)) {
            queueClipEvents(4, 0, 0);
            AptValue *handler = findChild(StringPool::GetString(0x75), 0);
            if (handler && handler->getIsDefined() && handler->isScriptFunction()) {
                gAptActionInterpreter.callFunction(this, handler->c_scriptfunction(), 0);
                gAptActionInterpreter.stackPop();
            }
        }
        setGCRoot(0);
        mCharacterInst->PreDestroy();
        mCharacterInst->DestroyGCPointers();
        delete mCharacterInst;
        mCharacterInst = 0;
    }
    setASChanged(0);
    setHasClass(0);
}

void AptCIH::ensureStringAllocated(AptCIH *cih)
{
    AptCharacterTextInst *text = getTextInst();
    AptCharacter *character = text->mCharacter;
    text->UpdateText(cih);
    if (text->mTextFlags & 1)
        return;
    if (text->mString && text->mString != &emptyAssetString)
        gAptFuncs.mUnloadString(text->mString, text->mTextFlags);
    AptCharacterAnimation *movie = &cih->c_cih(false)->mCharacterInst->mCharacter->mOwner->mAnimation;
    if (text->mText.IsEmpty()) {
        text->mString = &emptyAssetString;
        if (text->mAutoSize != 3) {
            text->mX2 = text->mX1 + 4.0f;
            text->mY2 = text->mY1 + 4.0f;
        }
        text->field_0x44 = 0.0f;
        text->field_0x48 = 0.0f;
    } else {
        AptStringParms parms;
        parms.field_0x24 = character->mText.field_0x24;
        parms.field_0x28 = character->mText.field_0x28;
        parms.mAlign = text->field_0x3C;
        parms.mAutoSize = text->mAutoSize;
        parms.mFontSize = text->mFontSize;
        if (text->mFormat && text->mFormat->mColour != -1)
            parms.mColour = text->mFormat->mColour | 0xFF000000;
        else
            parms.mColour = text->field_0x24;
        parms.mScroll = text->mScroll;
        if (text->mFormat && !text->mFormat->mFont.IsEmpty())
            parms.mFont = text->mFormat->mFont.c_str();
        else if (character->mText.mFont >= 0)
            parms.mFont = movie->mCharacters[text->mFont]->mFont.mName;
        else
            parms.mFont = 0;
        parms.mText = text->mText.c_str();
        parms.mX1 = text->mX1;
        parms.mX2 = text->mX2;
        parms.mY1 = text->mY1;
        parms.mY2 = text->mY2;
        parms.mBackgroundColour = text->field_0x30;
        parms.mBorderColour = text->field_0x34;
        parms.mBackground = text->mFlag2;
        parms.mBorder = text->mFlag1;
        parms.mFlags = text->mTextFlags;
        parms.mString = text->mString;
        if (!text->mFormat) {
            parms.mStyle = 0;
            parms.field_0x64 = -1;
            parms.field_0x68 = -1;
            parms.field_0x6C = -1;
        } else {
            if (text->mFormat->mStyle == 2)
                parms.mStyle = 0;
            else
                parms.mStyle = text->mFormat->mStyle;
            parms.field_0x64 = text->mFormat->field_0x14;
            parms.field_0x68 = text->mFormat->field_0x18;
            parms.field_0x6C = text->mFormat->field_0x1C;
        }
        text->mString = gAptFuncs.mLoadString(&parms);
        if (text->mAutoSize != 3) {
            float oldWidth = text->mX2 - text->mX1;
            float width = parms.mX2 - parms.mX1;
            if (text->mAutoSize == 2)
                setProceduralProperty(AptProceduralProperty_X, mMatrix.tx - (width - oldWidth) * 0.5f, true);
            else if (text->mAutoSize == 1)
                setProceduralProperty(AptProceduralProperty_X, mMatrix.tx + oldWidth - width, true);
        }
        text->mX1 = parms.mX1;
        text->mX2 = parms.mX2;
        text->mY1 = parms.mY1;
        text->mY2 = parms.mY2;
        text->mMaxScroll = parms.mMaxScroll;
        if (text->mScroll > text->mMaxScroll)
            text->mScroll = text->mMaxScroll;
        text->field_0x44 = parms.field_0x40;
        text->field_0x48 = parms.field_0x44;
        text->field_0x4C = parms.field_0x20;
    }
    text->mTextFlags = 1;
}

AptCIH::~AptCIH()
{
    ClearCIH(false);
    if (getZombieState() != 1)
        AptDisplayListState::remove(this);
    if (mRotation)
        gpNonGCPoolManager->Deallocate(mRotation, sizeof(float));
}
