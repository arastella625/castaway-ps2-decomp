// The scripts' reads of the members of a movie clip, button or text field (Wii:
// AptCharacter.cpp), in a file of its own because of its two switch tables.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptAnimation.h"
#include "AptCIH.h"
#include "AptTextFormat.h"
#include "_Apt.h"
#include "AptString.h"
#include "AptGlobal.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "AptBoolean.h"
#include "StringPool.h"
#include "AptNativeFunction.h"

#define APTCHARACTER_FILE APT_SOURCE_DIR "AptCharacter.cpp"

// The string codes of autoSize's values.
enum {
    kStringCenter = 0x29,
    kStringLeft = 0x56,
    kStringNone = 0x61,
    kStringRight = 0x7e
};

// A text field whose text has changed is laid out before it is measured.
#define ENSURE_STRING_ALLOCATED()                                                                 \
    if (inst->mTextFlags & 4)                                                                     \
        context->c_cih(false)->ensureStringAllocated(context->c_cih(false)->mParent);

AptValue *AptCharacterInst::objectMemberLookup(AptValue *context, const AptNativeString *name)
{
    if (context->c_cih(false)->isTextInst()) {
        const AptMemberName *member = TextMembersIndex::in_word_set(name->c_str(), name->Size());
        if (member) {
            AptCharacterTextInst *inst = context->c_cih(false)->getTextInst();
            switch (member->mCode) {
            case 1: { // autoSize
                AptString *string = AptString::Create();
                switch (inst->mAutoSize) {
                case 0:
                    string->cpy(StringPool::GetString(kStringLeft));
                    break;
                case 1:
                    string->cpy(StringPool::GetString(kStringRight));
                    break;
                case 2:
                    string->cpy(StringPool::GetString(kStringCenter));
                    break;
                case 3:
                    string->cpy(StringPool::GetString(kStringNone));
                    break;
                default:
                    string->cpy(StringPool::GetString(kStringNone));
                    break;
                }
                return string;
            }
            case 2: // background
                return AptBoolean::Create(inst->mFlag2);
            case 3: // backgroundColor
                return AptInteger::Create(inst->field_0x30 & 0xFFFFFF);
            case 4: // border
                return AptBoolean::Create(inst->mFlag1);
            case 5: // borderColor
                return AptInteger::Create(inst->field_0x34 & 0xFFFFFF);
            case 7: // length
                inst->UpdateText(context->c_cih(false));
                return AptInteger::Create(inst->mText.Size());
            case 8: // maxChars
                return gpUndefinedValue;
            case 9: // maxscroll
                ENSURE_STRING_ALLOCATED()
                return AptInteger::Create(inst->mMaxScroll);
            case 10: // multiline
                return AptBoolean::Create((inst->mCharacter->mText.field_0x24 & 0xFFFFFF) != 0);
            case 11: // scroll
                ENSURE_STRING_ALLOCATED()
                return AptInteger::Create(inst->mScroll);
            case 12: { // text
                inst->UpdateText(context->c_cih(false));
                AptString *string = AptString::Create();
                string->mString = inst->mText;
                return string;
            }
            case 13: // textColor
                return AptInteger::Create(inst->field_0x24 & 0xFFFFFF);
            case 14: // textHeight
                ENSURE_STRING_ALLOCATED()
                return AptFloat::Create(inst->field_0x48);
            case 15: // textWidth
                ENSURE_STRING_ALLOCATED()
                return AptFloat::Create(inst->field_0x44);
            case 16: { // type
                AptString *string = AptString::Create();
                string->cpy("dynamic");
                return string;
            }
            case 17: // variable
                if (!inst->mVariable.IsEmpty()) {
                    AptString *string = AptString::Create();
                    string->mString = inst->mVariable;
                    return string;
                }
                return gpUndefinedValue;
            case 18: // wordWrap
                return AptBoolean::Create((inst->mCharacter->mText.field_0x28 & 0xFFFFFF) != 0);
            case 19: { // _height
                AptRect rect;
                ENSURE_STRING_ALLOCATED()
                context->c_cih(false)->getBoundingRect(&rect);
                float height = rect.y2 - rect.y1;
                height = height >? 0.0f;
                return AptFloat::Create(height);
            }
            case 20: { // _width
                AptRect rect;
                ENSURE_STRING_ALLOCATED()
                context->c_cih(false)->getBoundingRect(&rect);
                float width = rect.x2 - rect.x1;
                width = width >? 0.0f;
                return AptFloat::Create(width);
            }
            case 21: // mouseWheelEnabled
                return AptBoolean::Create(inst->mMouseWheel);
            }
        }
    }
    const AptMemberName *member = (context && context->isCIH(false))
                                      ? SpriteMembersIndex::in_word_set(name->c_str(), name->Size())
                                      : 0;
    if (member) {
        AptCIH *cih = context->c_cih(false);
        AptCharacterInst *inst = cih->getCharacterInst();
        float number;
        switch (member->mCode) {
        case 1: // _x
            if (cih->isTextInst()) {
                AptCharacterTextInst *text = cih->getTextInst();
                if (text->mAutoSize != 3 && text->mAutoSize != 0 && (text->mTextFlags & 4))
                    cih->ensureStringAllocated(cih->mParent);
            }
            number = cih->GetProceduralProperty(AptProceduralProperty_X);
            break;
        case 2: // _y
            number = cih->GetProceduralProperty(AptProceduralProperty_Y);
            break;
        case 7: // _alpha
            number = cih->GetProceduralProperty(AptProceduralProperty_Alpha);
            break;
        case 8: // _visible
            if (cih->GetProceduralProperty(AptProceduralProperty_Visible) == 1.0f)
                return AptBoolean::Create(true);
            return AptBoolean::Create(false);
        case 5: // _currentframe
            number = cih->getSpriteInstBase()->mCurrentFrame + 1;
            break;
        case 24: // setInterval
            return gpCBsetInterval;
        case 25: // clearInterval
            return gpCBclearInterval;
        case 26: // isNaN
            return gpCBisNaN;
        case 27: // unescape
            return gpCBunescape;
        case 28: // escape
            return gpCBescape;
        case 29: // Boolean
            return gpCBboolean;
        case 12: { // _target
            EAStringC target;
            AptActionInterpreter::getName2(cih, target);
            AptString *string = AptString::Create();
            string->mString = target;
            return string;
        }
        case 9: // _width
            number = cih->GetProceduralProperty(AptProceduralProperty_Width);
            break;
        case 10: // _height
            number = cih->GetProceduralProperty(AptProceduralProperty_Height);
            break;
        case 3: // _xscale
            number = cih->GetProceduralProperty(AptProceduralProperty_XScale);
            break;
        case 4: // _yscale
            number = cih->GetProceduralProperty(AptProceduralProperty_YScale);
            break;
        case 11: // _rotation
            number = cih->GetProceduralProperty(AptProceduralProperty_Rotation);
            break;
        case 6: // _totalframes
            number = inst->mCharacter->mMovie.mFrameCount;
            break;
        case 13: // _framesloaded
            number = inst->mCharacter->mMovie.mFrameCount;
            break;
        case 21: { // _xmouse
            AptMatrix matrix = gIdentityMatrix;
            for (AptCIH *clip = cih; clip; clip = clip->mParent)
                AptRenderingContext::multMatrix(&matrix, &clip->mMatrix, &matrix);
            number = (gpPool->mMouseX - matrix.tx) * matrix.a - (gpPool->mMouseY - matrix.ty) * matrix.b;
            break;
        }
        case 22: { // _ymouse
            AptMatrix matrix = gIdentityMatrix;
            for (AptCIH *clip = cih; clip; clip = clip->mParent)
                AptRenderingContext::multMatrix(&matrix, &clip->mMatrix, &matrix);
            number = (gpPool->mMouseX - matrix.tx) * matrix.c + (gpPool->mMouseY - matrix.ty) * matrix.d;
            break;
        }
        case 118:
            APT_NATIVE_METHOD(hitTest, APTCHARACTER_FILE, 0x9b3)
        case 126:
            APT_NATIVE_METHOD(startDrag, APTCHARACTER_FILE, 0x9b7)
        case 106:
            APT_NATIVE_METHOD(loadVariables, APTCHARACTER_FILE, 0x9bb)
        case 103:
            APT_NATIVE_METHOD(gotoAndPlay, APTCHARACTER_FILE, 0x9c0)
        case 104:
            APT_NATIVE_METHOD(gotoAndStop, APTCHARACTER_FILE, 0x9c5)
        case 100:
            APT_NATIVE_METHOD(attachMovie, APTCHARACTER_FILE, 0x9ca)
        case 107:
            APT_NATIVE_METHOD(play, APTCHARACTER_FILE, 0x9cf)
        case 110:
            APT_NATIVE_METHOD(stop, APTCHARACTER_FILE, 0x9d4)
        case 108:
            APT_NATIVE_METHOD(prevFrame, APTCHARACTER_FILE, 0x9d9)
        case 113:
            APT_NATIVE_METHOD(nextFrame, APTCHARACTER_FILE, 0x9de)
        case 112:
            APT_NATIVE_METHOD(getBytesTotal, APTCHARACTER_FILE, 0x9e3)
        case 111:
            APT_NATIVE_METHOD(getBytesLoaded, APTCHARACTER_FILE, 0x9e9)
        case 101:
            APT_NATIVE_METHOD(duplicateMovieClip, APTCHARACTER_FILE, 0x9ee)
        case 109:
            APT_NATIVE_METHOD(removeMovieClip, APTCHARACTER_FILE, 0x9f3)
        case 105:
            APT_NATIVE_METHOD(loadMovie, APTCHARACTER_FILE, 0x9f7)
        case 121:
            APT_NATIVE_METHOD(unloadMovie, APTCHARACTER_FILE, 0x9fb)
        case 114:
            APT_NATIVE_METHOD(createTextField, APTCHARACTER_FILE, 0xa00)
        case 119:
            APT_NATIVE_METHOD(removeTextField, APTCHARACTER_FILE, 0xa04)
        case 115:
            APT_NATIVE_METHOD(getDepth, APTCHARACTER_FILE, 0xa08)
        case 117:
            APT_NATIVE_METHOD(getBounds, APTCHARACTER_FILE, 0xa0c)
        case 116:
            APT_NATIVE_METHOD(createEmptyMovieClip, APTCHARACTER_FILE, 0xa10)
        case 120:
            APT_NATIVE_METHOD(swapDepths, APTCHARACTER_FILE, 0xa14)
        case 122:
            APT_NATIVE_METHOD(setMask, APTCHARACTER_FILE, 0xa18)
        case 127:
            APT_NATIVE_METHOD(localToGlobal, APTCHARACTER_FILE, 0xa1c)
        case 14: { // _name
            AptString *string = AptString::Create();
            string->mString = cih->mName;
            return string;
        }
        case 16: { // _url
            AptString *string = AptString::Create();
            EAStringC url;
            AptActionInterpreter::getName(context->c_cih(false), url);
            string->cpy(url.c_str());
            return string;
        }
        case 124:
            APT_NATIVE_METHOD(getTextFormat, APTCHARACTER_FILE, 0xa2f)
        case 123:
            APT_NATIVE_METHOD(getNewTextFormat, APTCHARACTER_FILE, 0xa33)
        case 125:
            APT_NATIVE_METHOD(setTextFormat, APTCHARACTER_FILE, 0xa37)
        default:
            return 0;
        }
        return AptFloat::Create(number);
    }
    return 0;
}
