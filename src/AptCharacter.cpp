#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "AptTextFormat.h"
#include "_Apt.h"
#include "AptString.h"
#include "AptObject.h"
#include "AptGlobal.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "AptBoolean.h"
#include "Apt.h"
#include "AptFile.h"
#include "AptLinker.h"
#include "AptNativeFunction.h"

#define APTCHARACTER_FILE APT_SOURCE_DIR "AptCharacter.cpp"

void AptCharacter::render(AptRenderingContext *context, AptMaskRenderOperation operation, AptMatrix *matrix)
{
    if (matrix) {
        context->pushVertexMatrix();
        context->appendVertexMatrix(matrix);
    }
    switch (mType) {
    case 1:
        gAptFuncs.mDrawShape(mShape.mShape, operation);
        break;
    }
    if (matrix)
        context->popVertexMatrix();
}

void AptCharacter::_getBoundingRect(AptRenderingContext *context, AptRect *rect, AptMatrix *matrix)
{
    if (matrix) {
        context->pushVertexMatrix();
        context->appendVertexMatrix(matrix);
    }
    switch (mType) {
    case 1:
        context->expandBoundingRect(rect, &mShape.mBounds);
        break;
    case 10:
        context->expandBoundingRect(rect, &mShape.mBounds);
        break;
    case 11:
        break;
    }
    if (matrix)
        context->popVertexMatrix();
}

AptCharacterSpriteInstBase::AptCharacterSpriteInstBase()
{
    mActions = 0;
    mFlag24 = 0;
    mPlaying = 1;
    field_0x28 = 0;
    mCustomRender = 0;
    mClipActions = 0;
    SetNativeHash(new AptNativeHash(8));
    mCurrentFrame = -1;
    mOwnsCharacter = 0;
    AptValue *prototype =
        gpGlobalGlobalObject->Lookup(StringPool::GetString(0x5e))->GetNativeHashVirtual()->GetPrototype();
    GetNativeHash()->Set__Proto__(prototype);
}

AptCharacterSpriteInstBase::~AptCharacterSpriteInstBase()
{
    if (mOwnsCharacter == 1)
        gpNonGCPoolManager->Deallocate(mCharacter, sizeof(AptCharacter));
}

void AptCharacterSpriteInstBase::PreDestroy()
{
    mDisplayList.PreDestroy();
}

void AptCharacterTextInst::SetText(AptCIH *cih)
{
    if (mVariable.IsEmpty())
        return;
    if (mVariable.c_str()[0] == '$') {
        mText = mVariable;
        return;
    }
    AptCIH *scope = cih;
    while (scope && !scope->isSpriteInstBase(false)) {
        if (!scope->mParent)
            break;
        scope = scope->mParent;
    }
    AptValue *value = gAptActionInterpreter.getVariable(scope, 0, &mVariable, 1, 1, 0);
    if (value->isUndefined()) {
        AptString *string = AptString::Create();
        if (mCharacter->mText.mText)
            string->mString = EAStringC(mCharacter->mText.mText);
        else
            string->mString = EAStringC("");
        mText = *string->GetInternalString();
        gAptActionInterpreter.setVariable(scope, 0, &mVariable, string, 1, 1, 0);
    } else {
        value->toString(mText);
    }
}

void AptCharacterTextInst::UpdateText(AptCIH *cih)
{
    if (mVariable.IsEmpty() || mVariable.c_str()[0] == '$')
        return;
    EAStringC text;
    AptCIH *scope = cih;
    while (scope && !scope->isSpriteInstBase(false)) {
        if (!scope->mParent)
            break;
        scope = scope->mParent;
    }
    AptValue *value = gAptActionInterpreter.getVariable(scope, 0, &mVariable, 1, 1, 0);
    if (value->isUndefined()) {
        if (mCharacter->mText.mText)
            text = mCharacter->mText.mText;
        else
            text = "";
    } else {
        value->toString(text);
    }
    int changed = !mText.EqualsInline(text);
    if (changed) {
        mText = text;
        mTextFlags = (mTextFlags & ~1u) | 2;
    }
}

AptCharacterTextInst::AptCharacterTextInst()
{
    mString = 0;
    mMaxScroll = 1;
    mScroll = 1;
    field_0x30 = 0xFFFFFFFF;
    field_0x34 = 0xFF000000;
    mAutoSize = 3;
    field_0x40 = 0;
    field_0x44 = 0.0f;
    field_0x48 = 0.0f;
    field_0x70 = 0;
    mFlag0 = 0;
    mFlag1 = 0;
    mFlag2 = 0;
    mMouseWheel = bDefaultMouseWheel;
    mFormat = 0;
}

AptCharacterTextInst::~AptCharacterTextInst()
{
    field_0x24 = 0;
    mFont = 0;
    mFontSize = 0.0f;
    if (mFormat) {
        delete mFormat;
        mFormat = 0;
    }
    if (mString && mString != &AptCIH::emptyAssetString) {
        gAptFuncs.mUnloadString(mString, 2);
        mString = 0;
    }
    if (mFlag0 && mCharacter)
        gpNonGCPoolManager->Deallocate(mCharacter, sizeof(AptCharacter));
}

// Wii: goes to a frame named by number, counted from 1, or by label.
AptValue *AptCharacterInst::_gotoAndX(AptValue *self, int count, int play)
{
    if (count < 1)
        return gpUndefinedValue;
    AptValue *target = gAptActionInterpreter.stackAt(0);
    AptCIH *cih = self->c_cih(false);
    if (!cih || cih->isLevelInst())
        return gpUndefinedValue;
    int frame;
    if (target->isString()) {
        AptCharacter *character = cih->getSpriteInstBase()->mCharacter;
        const EAStringC *label = target->c_string()->GetInternalString();
        frame = character->mMovie.labelToFrame(label) + 1;
    } else {
        frame = target->toInteger();
    }
    if (frame - 1 >= 0) {
        self->c_cih(false)->jumpToFrame(frame - 1);
        self->c_cih(false)->getSpriteInstBase()->mPlaying = play ? 1 : 0;
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_gotoAndStop(AptValue *self, int count)
{
    return _gotoAndX(self, count, 0);
}

AptValue *AptCharacterInst::sMethod_gotoAndPlay(AptValue *self, int count)
{
    return _gotoAndX(self, count, 1);
}

// The character a movie, or one of the movies it is inside, exports by that name; the clip's
// own movie is searched among its imports too.
static inline AptCharacter *findCharacterInLibrary(AptCIH *cih, EAStringC *name, bool imports)
{
    AptCharacterAnimation *animation = &cih->getCharacterInst()->mCharacter->mOwner->mAnimation;
    for (int i = 0; i < animation->mExportCount; i++) {
        if (name->EqualNoCase(animation->mExports[i].mName))
            return animation->mCharacters[animation->mExports[i].mCharacter];
    }
    if (imports) {
        for (int i = 0; i < animation->mImportCount; i++) {
            if (name->EqualNoCase(animation->mImports[i].mName))
                return animation->mCharacters[animation->mImports[i].mCharacter];
        }
    }
    AptCIH *parent = cih->c_cih(false)->mParent;
    if (parent)
        return findCharacterInLibrary(parent, name, false);
    return 0;
}

AptValue *AptCharacterInst::sMethod_attachMovie(AptValue *self, int count)
{
    AptValue *library = gAptActionInterpreter.stackAt(0);
    AptValue *newName = gAptActionInterpreter.stackAt(1);
    AptValue *depth = gAptActionInterpreter.stackAt(2);
    AptValue *initObject = count >= 4 ? gAptActionInterpreter.stackAt(3) : 0;
    EAStringC libraryName;
    library->toString(libraryName);
    AptCharacter *character = findCharacterInLibrary(self->c_cih(false), &libraryName, true);
    if (character) {
        EAStringC name;
        newName->toString(name);
        AptCIH *cih = self->c_cih(false);
        AptCIH *clip = cih->getSpriteInstBase()->mDisplayList.placeObject(
            0, depth->toInteger() + 0x4000, character, &name, cih, 1, -1, 0, 0, 0, 0.0f, initObject);
        gpPool->_tickNewInsts();
        if (clip)
            return clip;
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_loadMovie(AptValue *self, int count)
{
    AptValue *url = gAptActionInterpreter.stackAt(0);
    EAStringC path;
    url->toString(path);
    int length = path.Size();
    if (length == 0 || ((path[length - 1] == 'f' || path[length - 1] == 'F') &&
                        (path[length - 2] == 'w' || path[length - 2] == 'W') &&
                        (path[length - 3] == 's' || path[length - 3] == 'S') && path[length - 4] == '.')) {
        EAStringC movie;
        movie = path;
        if (length >= 4)
            movie.Delete(length - 4, 4);
        AptActionInterpreter::getName(self->c_cih(false), path);
        gpLinker->Load(movie, path);
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_unloadMovie(AptValue *self, int count)
{
    AptCIH *cih = self->c_cih(false);
    EAStringC name;
    AptActionInterpreter::getName(cih, name);
    gpLinker->Load("", name);
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_duplicateMovieClip(AptValue *self, int count)
{
    AptValue *name = gAptActionInterpreter.stackAt(0);
    AptValue *depthValue = gAptActionInterpreter.stackAt(1);
    AptValue *initObject = count >= 3 ? gAptActionInterpreter.stackAt(2) : 0;
    int depth = depthValue->toInteger();
    return gAptActionInterpreter._doCloneSprite(self->c_cih(false), 0, self->c_cih(false), name, depth + 0x4000,
                                                initObject);
}

AptValue *AptCharacterInst::sMethod_removeMovieClip(AptValue *self, int count)
{
    AptValue *object = 0;
    AptActionInterpreter::valueToObject(self->c_cih(false), 0, self->c_cih(false), &object);
    if (object && object->isCIH(false)) {
        AptCIH *cih = object->c_cih(false);
        cih->mParent->getSpriteInstBase()->mDisplayList.removeClonedObject(cih);
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_removeTextField(AptValue *self, int count)
{
    AptValue *object = 0;
    AptActionInterpreter::valueToObject(self->c_cih(false), 0, self->c_cih(false), &object);
    if (object && object->isCIH(false)) {
        AptCIH *cih = object->c_cih(false);
        cih->mParent->getSpriteInstBase()->mDisplayList.removeClonedObject(cih);
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_createTextField(AptValue *self, int count)
{
    if (count != 6)
        return gpUndefinedValue;
    AptValue *newName = gAptActionInterpreter.stackAt(0);
    AptValue *depthValue = gAptActionInterpreter.stackAt(1);
    AptValue *xValue = gAptActionInterpreter.stackAt(2);
    AptValue *yValue = gAptActionInterpreter.stackAt(3);
    AptValue *widthValue = gAptActionInterpreter.stackAt(4);
    AptValue *heightValue = gAptActionInterpreter.stackAt(5);
    int depth = depthValue->toInteger();
    float x = xValue->toFloat();
    float y = yValue->toFloat();
    float width = widthValue->toFloat();
    float height = heightValue->toFloat();
    EAStringC name;
    newName->toString(name);
    AptCIH *cih = self->c_cih(false);
    AptCharacter *character = new AptCharacter;
    character->mType = 2;
    character->mText.x1 = 0.0f;
    character->mText.y1 = 0.0f;
    character->mText.x2 = width;
    character->mText.y2 = height;
    character->mText.field_0x14 = 0;
    character->mText.field_0x18 = 0;
    character->mText.mFontSize = 12.0f;
    character->mText.field_0x20 = 0;
    character->mText.field_0x24 = 0;
    character->mText.field_0x28 = 0;
    character->mText.mText = 0;
    character->mText.mVariable = 0;
    character->mText.mFont = -1;
    character->mOwner = self->c_cih(false)->getCharacterInst()->mCharacter->mOwner;
    AptCharacterAnimation *animation = &self->c_cih(false)->getCharacterInst()->mCharacter->mOwner->mAnimation;
    for (int i = 0; i < animation->mCharacterCount; i++) {
        if (animation->mCharacters[i]->mType == 3) {
            character->mText.mFont = i;
            break;
        }
    }
    AptCIH *field = cih->getSpriteInstBase()->mDisplayList.placeObject(0, depth + 0x4000, character, &name, cih, 1,
                                                                       -1, 0, 0, 0, 0.0f, 0);
    if (field->isTextInst()) {
        AptCharacterTextInst *text = field->getTextInst();
        text->mFlag0 = 1;
        text->mFlag1 = 0;
        text->mFlag2 = 0;
        text->field_0x34 = 0xFF000000;
        text->field_0x30 = 0xFFFFFFFF;
        text->mY2 = character->mText.y2;
        text->mX1 = character->mText.x1;
        text->mX2 = character->mText.x2;
        text->mY1 = character->mText.y1;
        text->field_0x44 = 0.0f;
        text->field_0x48 = 0.0f;
        text->field_0x24 = 0;
        text->mFontSize = 12.0f;
        text->field_0x3C = character->mText.field_0x14;
        text->mFont = character->mText.mFont;
        text->mTextFlags = 6;
        field->setProceduralProperty(AptProceduralProperty_X, x, false);
        field->setProceduralProperty(AptProceduralProperty_Y, y, false);
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_getDepth(AptValue *self, int count)
{
    if (self->isCIH(false))
        return AptInteger::Create(self->c_cih(false)->mDepth - 0x4000);
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_swapDepths(AptValue *self, int count)
{
    if (count != 1 && self->isCIH(false))
        return gpUndefinedValue;
    AptCIH *cih = self->c_cih(false);
    AptValue *target = gAptActionInterpreter.stackAt(0);
    AptCIH *other = 0;
    AptCIH *before = 0;
    if (target->isCIH(false)) {
        other = target->c_cih(false);
    } else if (target->isString()) {
        EAStringC name;
        target->toString(name);
        cih->mParent->getSpriteInstBase()->mDisplayList.mState->findInst(0, &name, &before, &other);
    } else if (target->isInteger() || target->isFloat()) {
        int depth = target->toInteger() + 0x4000;
        if (depth == cih->mDepth)
            return gpUndefinedValue;
        cih->mParent->getSpriteInstBase()->mDisplayList.mState->findInst(depth, 0, &before, &other);
    }
    if (other && other->getIsDefined() && other != cih) {
        int depth = other->c_cih(false)->mDepth;
        other->c_cih(false)->mDepth = cih->mDepth;
        cih->mDepth = depth;
        AptDisplayListState::remove(other);
        AptDisplayListState::remove(cih);
        cih->mParent->getSpriteInstBase()->mDisplayList.mState->insert(cih->mDepth, cih);
        cih->mParent->getSpriteInstBase()->mDisplayList.mState->insert(other->mDepth, other);
        cih->Release(__PRETTY_FUNCTION__, APTCHARACTER_FILE, 0x4a2);
        other->Release(__PRETTY_FUNCTION__, APTCHARACTER_FILE, 0x4a3);
    } else if (target->isInteger() || target->isFloat()) {
        AptDisplayListState::remove(cih);
        cih->mParent->getSpriteInstBase()->mDisplayList.mState->insert(target->toInteger() + 0x4000, cih);
        cih->Release(__PRETTY_FUNCTION__, APTCHARACTER_FILE, 0x4aa);
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_setMask(AptValue *self, int count)
{
    if (count != 1 && self->isCIH(false))
        return gpUndefinedValue;
    AptCIH *cih = self->c_cih(false);
    AptValue *mask = gAptActionInterpreter.stackAt(0);
    if (!mask->isCIH(false)) {
        if (mask == gpUndefinedValue) {
            cih->getCharacterInst()->field_0x0 = -1;
            return gpUndefinedValue;
        } else {
            return gpUndefinedValue;
        }
    } else {
        AptCIH *clip = mask->c_cih(false);
        if (clip && clip->getIsDefined()) {
            int depth = clip->mDepth;
            clip->c_cih(false)->mDepth = cih->mDepth;
            cih->getCharacterInst()->field_0x0 = depth + 1;
        }
        return gpUndefinedValue;
    }
}

// The box in the coordinates of the clip given, or of this one.
AptValue *AptCharacterInst::sMethod_getBounds(AptValue *self, int count)
{
    if (count > 1)
        return gpUndefinedValue;
    AptCIH *space = self->c_cih(false);
    if (count == 1) {
        AptValue *value = gAptActionInterpreter.stackAt(0);
        if (value->isUndefined())
            return gpUndefinedValue;
        space = value->c_cih(false);
    }
    AptObject *bounds = new AptObject((AptVirtualFunctionTable_Indices)0x1b, 8);
    AptRect rect;
    self->c_cih(false)->getBoundingRect(&rect);
    rect.x2 -= space->mMatrix.tx;
    rect.x1 -= space->mMatrix.tx;
    rect.y1 -= space->mMatrix.ty;
    rect.y2 -= space->mMatrix.ty;
    AptFloat *number = AptFloat::Create(rect.x2);
    bounds->Set(StringPool::GetString(0xad), number);
    number = AptFloat::Create(rect.x1);
    bounds->Set(StringPool::GetString(0xae), number);
    number = AptFloat::Create(rect.y2);
    bounds->Set(StringPool::GetString(0xb0), number);
    number = AptFloat::Create(rect.y1);
    bounds->Set(StringPool::GetString(0xb1), number);
    return bounds;
}

// BUG: with a lock argument and no limits, the first limit is still read from the stack.
AptValue *AptCharacterInst::sMethod_startDrag(AptValue *self, int count)
{
    self->AddRef(__PRETTY_FUNCTION__, APTCHARACTER_FILE, 0x540);
    gpPool->mDragged = self;
    gpPool->mDragOffsetX = 0.0f;
    gpPool->mDragOffsetY = 0.0f;
    gpPool->mDragLimits.x1 = -9999.0f;
    gpPool->mDragLimits.y1 = -9999.0f;
    gpPool->mDragLimits.x2 = -9999.0f;
    gpPool->mDragLimits.y2 = -9999.0f;
    if (count == 0 || !gAptActionInterpreter.stackAt(0)->toInteger()) {
        gpPool->mDragOffsetX = gpPool->mMouseX - self->c_cih(false)->mMatrix.tx;
        gpPool->mDragOffsetY = gpPool->mMouseY - self->c_cih(false)->mMatrix.ty;
    }
    if (count > 0) {
        gpPool->mDragLimits.x1 = gAptActionInterpreter.stackAt(1)->toFloat();
        gpPool->mDragLimits.y1 = 0.0f;
        gpPool->mDragLimits.x2 = 0.0f;
        gpPool->mDragLimits.y2 = 0.0f;
    }
    if (count > 1)
        gpPool->mDragLimits.y1 = gAptActionInterpreter.stackAt(2)->toFloat();
    if (count > 2)
        gpPool->mDragLimits.x2 = gAptActionInterpreter.stackAt(3)->toFloat();
    if (count > 3)
        gpPool->mDragLimits.y2 = gAptActionInterpreter.stackAt(4)->toFloat();
    return gpUndefinedValue;
}

#ifdef NON_MATCHING
// 9 of 269 words: x and y have $f21 and $f20 where the game has them the other way round.
// Tried: the order and form of the declarations and of the four tests, the box declared first,
// an else for the shape test, the two values in a local each, an inline box test.
// Whether the boxes of two clips overlap, or a point is in this one's box or on its shape.
AptValue *AptCharacterInst::sMethod_hitTest(AptValue *self, int count)
{
    if (count == 1) {
        AptValue *target = gAptActionInterpreter.stackAt(0);
        if (target->isCIH(true)) {
            AptCIH *other = target->c_cih(false);
            AptRect mine;
            AptRect theirs;
            self->c_cih(false)->getBoundingRect(&mine);
            other->getBoundingRect(&theirs);
            if (theirs.x1 <= mine.x2 && theirs.x2 >= mine.x1 && theirs.y2 >= mine.y1 && theirs.y1 <= mine.y2)
                return AptInteger::Create(1);
        }
    } else if (count > 1) {
        int shape = 0;
        float x = gAptActionInterpreter.stackAt(0)->toFloat();
        float y = gAptActionInterpreter.stackAt(1)->toFloat();
        if (count > 2)
            shape = gAptActionInterpreter.stackAt(2)->toInteger();
        if (shape)
            return AptInteger::Create(gAptFuncs.mHitTestShape(self, x, y));
        AptRect box;
        self->c_cih(false)->getBoundingRect(&box);
        if (x >= box.x1 && x <= box.x2 && y >= box.y1 && y <= box.y2)
            return AptInteger::Create(1);
    }
    return AptInteger::Create(0);
}
#endif

AptValue *AptCharacterInst::sMethod_createEmptyMovieClip(AptValue *self, int count)
{
    if (count != 2)
        return gpUndefinedValue;
    AptValue *newName = gAptActionInterpreter.stackAt(0);
    int depth = gAptActionInterpreter.stackAt(1)->toInteger();
    AptCharacter *character = new AptCharacter;
    character->mType = 5;
    character->mMovie.mFrameCount = 0;
    character->mMovie.mFrames = 0;
    character->mMovie.mLabels = 0;
    character->mOwner = self->c_cih(false)->getCharacterInst()->mCharacter->mOwner->mAnimation.mCharacters[0];
    EAStringC name;
    newName->toString(name);
    AptCIH *cih = self->c_cih(false);
    AptCIH *clip = cih->getSpriteInstBase()->mDisplayList.placeObject(0, depth + 0x4000, character, &name, cih, 1, -1,
                                                                      0, 0, 0, 0.0f, 0);
    if (clip->isCIH(false))
        clip->getSpriteInstBase()->mOwnsCharacter = 1;
    if (clip)
        return clip;
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_loadVariables(AptValue *self, int count)
{
    if (count > 0) {
        AptValue *value = gAptActionInterpreter.stackAt(0);
        EAStringC url;
        value->toString(url);
        gAptActionInterpreter.loadVariables(self, 0, &url);
    }
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_stop(AptValue *self, int count)
{
    if (self->c_cih(false)->isSpriteInstBase(false))
        self->c_cih(false)->getSpriteInstBase()->mPlaying = 0;
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_play(AptValue *self, int count)
{
    if (self->c_cih(false)->isSpriteInstBase(false))
        self->c_cih(false)->getSpriteInstBase()->mPlaying = 1;
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_nextFrame(AptValue *self, int count)
{
    self->c_cih(false)->jumpToFrame(self->c_cih(false)->getSpriteInstBase()->mCurrentFrame + 1);
    self->c_cih(false)->getSpriteInstBase()->mPlaying = 0;
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_prevFrame(AptValue *self, int count)
{
    self->c_cih(false)->jumpToFrame(self->c_cih(false)->getSpriteInstBase()->mCurrentFrame - 1);
    self->c_cih(false)->getSpriteInstBase()->mPlaying = 0;
    return gpUndefinedValue;
}

AptValue *AptCharacterInst::sMethod_getBytesTotal(AptValue *self, int count)
{
    EAStringC file;
    if (!self->c_cih(false)->mCharacterInst)
        return AptFloat::Create(0.0f);
    if (self->isCIH(false) && self->c_cih(false)->isAnimationInst(false))
        file += self->c_cih(false)->getAnimationInst()->mFile->GetName();
    float size = 0.0f;
    if (self->c_cih(false)->isAnimationInst(false))
        size = gAptFuncs.mGetBytesTotal(file.c_str(), 0);
    return AptFloat::Create(size);
}

AptValue *AptCharacterInst::sMethod_getBytesLoaded(AptValue *self, int count)
{
    EAStringC file;
    if (self->isCIH(false) && self->c_cih(false)->isAnimationInst(false))
        file += self->c_cih(false)->getAnimationInst()->mFile->GetName();
    float size = 0.0f;
    if (self->c_cih(false)->isAnimationInst(false))
        size = gAptFuncs.mGetBytesLoaded(file.c_str(), 0);
    return AptFloat::Create(size);
}

inline int AptValue::isTextFormat() const
{
    int result = 0;
    if (getVtblIndex() == 0x24 && !isUndefined())
        result = 1;
    return result;
}

AptValue *AptCharacterInst::sMethod_setTextFormat(AptValue *self, int count)
{
    if (count > 3)
        return gpUndefinedValue;
    AptValue *value = gAptActionInterpreter.stackAt(0);
    if (value->getIsDefined() && value->isTextFormat()) {
        AptCharacterTextInst *text = self->c_cih(false)->getTextInst();
        AptTextFormat *format = (AptTextFormat *)value;
        unsigned int style;
        if (!text->mFormat) {
            text->mFormat = new TextFormat(format);
            style = text->mFormat->mStyle | format->mStyle;
        } else {
            style = text->mFormat->mStyle | format->mStyle;
            text->mFormat->copyTextFormatObj(format);
        }
        text->mFormat->mStyle = style;
        if (!format->mFont.IsEmpty())
            text->mFormat->mFont = format->mFont;
        if (format->mColour != -1)
            text->mTextFlags = (text->mTextFlags & ~1u) | 0x10400;
        if (format->mSize != -1.0f) {
            text->mFontSize = format->mSize;
            if ((int)text->mFontSize <= 0)
                text->mFontSize = 1.0f;
            text->mTextFlags = (text->mTextFlags & ~1u) | 0x10004;
        }
        if (format->mAlign != 3) {
            text->field_0x3C = format->mAlign;
            text->mTextFlags = (text->mTextFlags & ~1u) | 0x20004;
        }
        if (format->mColour != -1)
            text->mTextFlags |= 0x400;
    }
    return gpUndefinedValue;
}

// The format new text gets.
AptValue *AptCharacterInst::sMethod_getNewTextFormat(AptValue *self, int count)
{
    if (count > 0)
        return gpUndefinedValue;
    if (!self->c_cih(false)->getTextInst()->mFormat)
        self->c_cih(false)->getTextInst()->mFormat =
            new TextFormat(gpUndefinedValue, -1.0f, 0xFFFFFFFF, -1, -1, -1, 0, 0, gpUndefinedValue, -1, -1, -1, 0);
    AptTextFormat *format = new AptTextFormat(self->c_cih(false)->getTextInst()->mFormat);
    if (format->mColour == -1)
        format->mColour = self->c_cih(false)->getTextInst()->field_0x24;
    AptCharacterAnimation *movie = &self->c_cih(false)->getCharacterInst()->mCharacter->mOwner->mAnimation;
    if (self->c_cih(false)->getTextInst()->mCharacter->mText.mFont < movie->mCharacterCount &&
        self->c_cih(false)->getTextInst()->mCharacter->mText.mFont != -1 &&
        movie->mCharacters[self->c_cih(false)->getTextInst()->mCharacter->mText.mFont]->mType == 3)
        format->mFont = EAStringC(
            movie->mCharacters[self->c_cih(false)->getTextInst()->mCharacter->mText.mFont]->mFont.mName);
    else
        format->mFont = EAStringC("");
    format->mAlign = self->c_cih(false)->getTextInst()->field_0x3C;
    format->mSize = self->c_cih(false)->getTextInst()->mFontSize;
    return format;
}

AptValue *AptCharacterInst::sMethod_getTextFormat(AptValue *self, int count)
{
    if (count > 2)
        return gpUndefinedValue;
    AptTextFormat *format =
        new AptTextFormat(gpUndefinedValue, 0.0f, 0xFFFFFFFF, 0, 0, 0, 0, 0, AptBoolean::Create(true), 0, 0, 0, 0);
    if (!self->c_cih(false)->getTextInst()->mFormat)
        self->c_cih(false)->getTextInst()->mFormat =
            new TextFormat(gpUndefinedValue, -1.0f, 0xFFFFFFFF, -1, -1, -1, 0, 0, gpUndefinedValue, -1, -1, -1, 0);
    format->copyTextFormatObj(self->c_cih(false)->getTextInst()->mFormat);
    if ((format->mStyle & 0x100000) != 0x100000)
        format->mStyle |= 0x100000;
    if ((format->mStyle & 0x1000000) != 0x1000000)
        format->mStyle |= 0x1000000;
    if ((format->mStyle & 0x10000) != 0x10000)
        format->mStyle |= 0x10000;
    if (format->mColour == -1)
        format->mColour = self->c_cih(false)->getTextInst()->field_0x24 & 0xFFFFFF;
    AptCharacterAnimation *movie = &self->c_cih(false)->getCharacterInst()->mCharacter->mOwner->mAnimation;
    if (self->c_cih(false)->getTextInst()->mCharacter->mText.mFont < movie->mCharacterCount &&
        self->c_cih(false)->getTextInst()->mCharacter->mText.mFont != -1 &&
        movie->mCharacters[self->c_cih(false)->getTextInst()->mCharacter->mText.mFont]->mType == 3)
        format->mFont = EAStringC(
            movie->mCharacters[self->c_cih(false)->getTextInst()->mCharacter->mText.mFont]->mFont.mName);
    else
        format->mFont = EAStringC("");
    format->mAlign = self->c_cih(false)->getTextInst()->field_0x3C;
    format->mSize = self->c_cih(false)->getTextInst()->mFontSize;
    return format;
}

// A point in this clip's coordinates in the movie's.
// BUG: the matrix's scale and rotation are never set, so what multMatrix makes of them is
// whatever the stack held.
AptValue *AptCharacterInst::sMethod_localToGlobal(AptValue *self, int count)
{
    if (count == 0)
        return gpUndefinedValue;
    AptObject *point = gAptActionInterpreter.stackAt(0)->c_object();
    EAStringC xName("x");
    EAStringC yName("y");
    AptValue *x = point->Lookup(&xName);
    AptValue *y = point->Lookup(&yName);
    AptMatrix matrix;
    matrix.tx = x->c_float()->GetFloat();
    matrix.ty = y->c_float()->GetFloat();
    for (AptCIH *cih = self->c_cih(false); cih; cih = cih->mParent)
        AptRenderingContext::multMatrix(&cih->mMatrix, &matrix, &matrix);
    x = AptFloat::Create(matrix.tx);
    point->Set(&xName, x);
    point->Set(&yName, AptFloat::Create(matrix.ty));
    return gpUndefinedValue;
}

inline unsigned int TextMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    int hash = length;
    switch (hash) {
    default:
    case 9:
        hash += values.mValue[(unsigned char)text[8]];
    case 8:
    case 7:
    case 6:
    case 5:
    case 4:
    case 3:
    case 2:
        hash += values.mValue[(unsigned char)text[1]];
    case 1:
        hash += values.mValue[(unsigned char)text[0]];
        break;
    }
    return hash;
}

const AptMemberName *TextMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 17 && length >= 4) {
        int key = hash(text, length);
        if (key <= 29 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}

void AptCharacterInst::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(gotoAndPlay, APTCHARACTER_FILE, 0x220)
    APT_RELEASE_NATIVE_METHOD(gotoAndStop, APTCHARACTER_FILE, 0x221)
    APT_RELEASE_NATIVE_METHOD(prevFrame, APTCHARACTER_FILE, 0x222)
    APT_RELEASE_NATIVE_METHOD(nextFrame, APTCHARACTER_FILE, 0x223)
    APT_RELEASE_NATIVE_METHOD(stop, APTCHARACTER_FILE, 0x224)
    APT_RELEASE_NATIVE_METHOD(play, APTCHARACTER_FILE, 0x225)
    APT_RELEASE_NATIVE_METHOD(loadVariables, APTCHARACTER_FILE, 0x226)
    APT_RELEASE_NATIVE_METHOD(attachMovie, APTCHARACTER_FILE, 0x227)
    APT_RELEASE_NATIVE_METHOD(loadMovie, APTCHARACTER_FILE, 0x228)
    APT_RELEASE_NATIVE_METHOD(unloadMovie, APTCHARACTER_FILE, 0x229)
    APT_RELEASE_NATIVE_METHOD(duplicateMovieClip, APTCHARACTER_FILE, 0x22a)
    APT_RELEASE_NATIVE_METHOD(removeMovieClip, APTCHARACTER_FILE, 0x22b)
    APT_RELEASE_NATIVE_METHOD(createTextField, APTCHARACTER_FILE, 0x22c)
    APT_RELEASE_NATIVE_METHOD(removeTextField, APTCHARACTER_FILE, 0x22d)
    APT_RELEASE_NATIVE_METHOD(getDepth, APTCHARACTER_FILE, 0x22e)
    APT_RELEASE_NATIVE_METHOD(getBounds, APTCHARACTER_FILE, 0x22f)
    APT_RELEASE_NATIVE_METHOD(hitTest, APTCHARACTER_FILE, 0x230)
    APT_RELEASE_NATIVE_METHOD(startDrag, APTCHARACTER_FILE, 0x231)
    APT_RELEASE_NATIVE_METHOD(createEmptyMovieClip, APTCHARACTER_FILE, 0x232)
    APT_RELEASE_NATIVE_METHOD(getNewTextFormat, APTCHARACTER_FILE, 0x233)
    APT_RELEASE_NATIVE_METHOD(getTextFormat, APTCHARACTER_FILE, 0x234)
    APT_RELEASE_NATIVE_METHOD(setTextFormat, APTCHARACTER_FILE, 0x235)
    APT_RELEASE_NATIVE_METHOD(getBytesTotal, APTCHARACTER_FILE, 0x236)
    APT_RELEASE_NATIVE_METHOD(getBytesLoaded, APTCHARACTER_FILE, 0x237)
    APT_RELEASE_NATIVE_METHOD(swapDepths, APTCHARACTER_FILE, 0x238)
    APT_RELEASE_NATIVE_METHOD(setMask, APTCHARACTER_FILE, 0x239)
    APT_RELEASE_NATIVE_METHOD(localToGlobal, APTCHARACTER_FILE, 0x23a)
}

void AptCharacterInst::DestroyGCPointers()
{
    if (mNativeHash)
        mNativeHash->DestroyGCPointers();
    field_0x10 = true;
}

AptNativeFunction::~AptNativeFunction()
{
}
