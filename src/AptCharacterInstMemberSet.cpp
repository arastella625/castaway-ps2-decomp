// The scripts' writes to the members of a movie clip, button or text field (Wii:
// AptCharacter.cpp), in a file of its own because the rebuild takes only one switch table per
// object.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptAnimation.h"
#include "AptCIH.h"
#include "AptTextFormat.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "StringPool.h"

// The game's second copy of the table AptNativeHash.cpp uses: a clip event's bit by its code
// - 200, -1 for codes that aren't events. The name's ending is ours.
extern const int aSpriteGperfToActionFlag_AptCharacter[]; // 0x4E2800

// The string codes of autoSize's values.
enum {
    kStringCenter = 0x29,
    kStringFalse = 0x34,
    kStringLeft = 0x56,
    kStringNone = 0x61,
    kStringRight = 0x7e,
    kStringTrue = 0xa8
};

// The handlers for the clip's own events; a clip with any of them stays in the pool's set of
// clips that want input.
#define APT_INPUT_EVENTS 0x200C0

#define SET_PROCEDURAL_PROPERTY(property)                             \
    if (!value->isUndefined()) {                                      \
        cih->setProceduralProperty(property, value->toFloat(), true); \
        return 1;                                                     \
    }                                                                 \
    return 0;

int AptCharacterInst::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    if (context->c_cih(false)->isTextInst()) {
        const AptMemberName *member = TextMembersIndex::in_word_set(name->c_str(), name->Size());
        if (member) {
            AptCharacterTextInst *inst = context->c_cih(false)->getTextInst();
            switch (member->mCode) {
            case 1: { // autoSize
                EAStringC text;
                value->toString(text);
                text.MakeLower();
                if (inst->mAutoSize == 3 && (text.NotEqualsInline(*StringPool::GetString(kStringFalse))
                        || text.NotEqualsInline(*StringPool::GetString(kStringNone))))
                    inst->mTextFlags |= 8;
                else
                    inst->mTextFlags |= 0x10;
                if (text.EqualsInline(*StringPool::GetString(kStringLeft))
                    || text.EqualsInline(*StringPool::GetString(kStringTrue)))
                    inst->mAutoSize = 0;
                else if (text.EqualsInline(*StringPool::GetString(kStringCenter)))
                    inst->mAutoSize = 2;
                else if (text.EqualsInline(*StringPool::GetString(kStringRight)))
                    inst->mAutoSize = 1;
                else if (text.EqualsInline(*StringPool::GetString(kStringFalse))
                         || text.EqualsInline(*StringPool::GetString(kStringNone)))
                    inst->mAutoSize = 3;
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 4;
                return 1;
            }
            case 2: // background
                inst->mFlag2 = value->toInteger();
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x20;
                return 1;
            case 3: // backgroundColor
                inst->field_0x30 = value->toInteger() | 0xFF000000;
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x40;
                return 1;
            case 4: // border
                inst->mFlag1 = value->toInteger();
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x80;
                return 1;
            case 5: // borderColor
                inst->field_0x34 = value->toInteger() | 0xFF000000;
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x100;
                return 1;
            case 6: // hscroll
                return 1;
            case 8: // maxChars
                return 1;
            case 10: // multiline
                inst->mCharacter->mText.field_0x24 = value->toInteger();
                break;
            case 11: { // scroll
                int scroll = value->toInteger();
                int before = inst->mScroll;
                if (inst->mTextFlags & 4)
                    context->c_cih(false)->ensureStringAllocated(context->c_cih(false)->mParent);
                inst->mScroll = scroll;
                if (scroll > inst->mMaxScroll)
                    inst->mScroll = inst->mMaxScroll;
                if (inst->mScroll < 1)
                    inst->mScroll = 1;
                if (before != inst->mScroll)
                    inst->mTextFlags = 0x204;
                break;
            }
            case 12: { // text
                EAStringC text;
                value->toString(text);
                if (inst->mText.NotEqualsInline(text)) {
                    inst->mText = text;
                    if (!inst->mVariable.IsEmpty()) {
                        AptCIH *scope = context->c_cih(false);
                        while (scope && !scope->isSpriteInstBase(false)) {
                            if (!scope->mParent)
                                break;
                            scope = scope->mParent;
                        }
                        AptString *string = AptString::Create();
                        string->mString = text;
                        gAptActionInterpreter.setVariable(scope, 0, &inst->mVariable, string, 1, 1, 0);
                    }
                    inst->mTextFlags = 0x204;
                }
                return 1;
            }
            case 13: // textColor
                inst->field_0x24 = value->toInteger() | 0xFF000000;
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x400;
                if (inst->mFormat)
                    inst->mFormat->mColour = inst->field_0x24 & 0xFFFFFF;
                return 1;
            case 16: // type
                return 1;
            case 17: { // variable
                EAStringC text;
                value->toString(text);
                if (inst->mVariable.NotEqualsInline(text)) {
                    inst->mVariable = text;
                    inst->SetText(context->c_cih(false));
                    inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x204;
                }
                return 1;
            }
            case 18: // wordWrap
                inst->mCharacter->mText.field_0x28 = value->toInteger();
                inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x1004;
                return 1;
            case 19: // _height
                if (!value->isUndefined()) {
                    float height = value->toFloat();
                    if (height < 0.0f)
                        return 1;
                    inst->mY2 = inst->mY1 + height;
                    inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x2004;
                    return 1;
                }
                return 0;
            case 20: // _width
                if (!value->isUndefined()) {
                    float width = value->toFloat();
                    if (width < 0.0f)
                        return 1;
                    inst->mX2 = inst->mX1 + width;
                    inst->mTextFlags = (inst->mTextFlags & ~1u) | 0x4004;
                    return 1;
                }
                return 0;
            case 7:  // length
            case 9:  // maxscroll
            case 14: // textHeight
            case 15: // textWidth
            case 21: // mouseWheelEnabled
                break;
            }
        }
    }
    if (context->c_cih(false)->isSpriteInstBase(false) || context->c_cih(false)->isButtonInst(false)
        || context->c_cih(false)->isTextInst() || context->c_cih(false)->isLevelInst()) {
        const AptMemberName *member = SpriteMembersIndex::in_word_set(name->c_str(), name->Size());
        if (member) {
            AptCIH *cih = context->c_cih(false);
            switch (member->mCode) {
            case 1: // _x
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_X)
            case 2: // _y
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_Y)
            case 11: // _rotation
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_Rotation)
            case 7: // _alpha
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_Alpha)
            case 3: // _xscale
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_XScale)
            case 4: // _yscale
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_YScale)
            case 8: // _visible
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_Visible)
            case 14: // _name
                cih->mParent->getCharacterInst()->GetNativeHash()->Unset(&cih->mName);
                value->toString(cih->mName);
                cih->mParent->getCharacterInst()->GetNativeHash()->Set(&cih->mName, cih);
                return 1;
            case 9: // _width
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_Width)
            case 10: // _height
                SET_PROCEDURAL_PROPERTY(AptProceduralProperty_Height)
            case 200: // onData
            case 203: // onEnterFrame
            case 207: // onLoad
            case 217: { // onUnload
                if (context->c_cih(false)->isTextInst())
                    return 0;
                int events = aSpriteGperfToActionFlag_AptCharacter[member->mCode - 200];
                cih->GetNativeHashVirtual()->Set(name, value);
                if (!value || value->isUndefined())
                    cih->RemoveEventHandler(events);
                else
                    cih->SetEventHandler(events);
                return 1;
            }
            case 201:
            case 202: // onDragOver
            case 204: // onKeyDown
            case 205: // onKeyUp
            case 208: // onMouseDown
            case 209: // onMouseMove
            case 210: // onMouseUp
            case 211: // onPress
            case 212: // onRelease
            case 213: // onReleaseOutside
            case 214: // onRollOut
            case 215: { // onRollOver
                if (context->c_cih(false)->isTextInst())
                    return 0;
                int events = aSpriteGperfToActionFlag_AptCharacter[member->mCode - 200];
                cih->GetNativeHashVirtual()->Set(name, value);
                if (!value || value->isUndefined()) {
                    cih->RemoveEventHandler(events);
                    if (context->c_cih(false)->isSpriteInst(false) && !cih->HasEvent(APT_INPUT_EVENTS)
                        && gpPool->mInputSet.has(cih))
                        gpPool->mInputSet.remove(cih);
                } else {
                    cih->SetEventHandler(events);
                    if ((context->c_cih(false)->isSpriteInst(false)
                         || context->c_cih(false)->isAnimationInst(false))
                        && !gpPool->mInputSet.has(cih))
                        gpPool->mInputSet.add(cih);
                }
                return 1;
            }
            }
            return 0;
        }
        if (!name->EqualNoCase("this"))
            return 0;
    }
    return 0;
}
