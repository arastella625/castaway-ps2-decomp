#include "AptActionInterpreter.h"
#include "AptScriptFunctionBase.h"
#include "AptString.h"
#include "AptCIH.h"
#include "Apt.h"
#include "common/StringFunctions.h"
#include "_Apt.h"

// Wii: the url prefix of a command to the game, "FSCommand:".
extern const char *FSCOMMAND; // 0x49DF98

void *AptActionInterpreter::PrepareForExecution(AptActionSetup *setup)
{
    return AptScriptFunctionBase::PushStaticData();
}

// Wii: a value thrown and not caught is turned to text (for a debug print the release build
// leaves out) and dropped; then the run's register frame closes.
void AptActionInterpreter::CleanupAfterExecution(void *base, AptActionSetup *setup)
{
    if (hasThrownValue()) {
        AptValue *thrown = getThrownValue();
        EAStringC text;
        thrown->toString(text);
        clearThrownValue();
    }
    AptScriptFunctionBase::PopStaticData(base);
}

// Wii: the clip's name in form 0, or "/" (the root) when that is empty.
void AptActionInterpreter::getName2(AptCIH *cih, EAStringC &name)
{
    name = EAStringC("");
    _getNameString(cih, name, (NameStringType)0);
    if (!name.Size())
        name = EAStringC("/");
}

void AptActionInterpreter::getName(AptCIH *cih, EAStringC &name)
{
    name = EAStringC("");
    _getNameString(cih, name, (NameStringType)1);
}

#ifdef NON_MATCHING
// 15 of 61 words differ (aligned; the verifier counts 34). With mIsDefined unsigned (round
// 12) the isCIH test now reads the bit as the game does; what is left is isString's: the game
// starts the result at 0 and sets it with movn from the bit, this build starts at 1 and clears
// it from isUndefined's xori. Tried: isCIH and isString as the Wii writes them, with the bit as
// (bool), as !!, or-ed in with |, taken into a bool local first; isString nested, as an
// assignment of !isUndefined(), and of the bit itself. The logic is the Wii's.
void AptActionInterpreter::valueToObject(AptValue *scope, AptValue *context, AptValue *value, AptValue **object)
{
    if (value->isCIH(false) || value->ContainsNativeHashVirtual()) {
        *object = value;
    } else if (value->isString()) {
        *object = getObject(scope, context, value->c_string()->GetInternalString());
    }
}
#endif

// Wii: these two are in _Apt.h.
void AptStringObject::setString(AptString *string)
{
    string->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "_Apt.h", 0x14f);
    mString = string;
}

// A String object has its string's members first, then its own.
AptValue *AptStringObject::objectMemberLookup(AptValue *context, const EAStringC *name) const
{
    AptValue *member = mString->objectMemberLookup(context, name);
    if (member)
        return member;
    return AptObject::objectMemberLookup(context, name);
}
int AptActionInterpreter::isFSCommand(const char *url)
{
    return strncmp(url, FSCOMMAND, strlen(FSCOMMAND)) == 0;
}

int AptActionInterpreter::doFSCommand(const char *url, const char *args)
{
    const char *command = url + strlen(FSCOMMAND);
    gAptFuncs.mFSCommand(command, args);
    return 1;
}

// nextFrame and prevFrame go to the frame and stop there.
void AptActionInterpreter::_FunctionAptActionNextFrame(AptActionInterpreter *interp, LocalContextT *context)
{
    AptCIH *cih = context->mScope->c_cih(false);
    cih->jumpToFrame(cih->getSpriteInstBase()->mCurrentFrame + 1);
    cih->getSpriteInstBase()->mPlaying = 0;
}

void AptActionInterpreter::_FunctionAptActionPrevFrame(AptActionInterpreter *interp, LocalContextT *context)
{
    AptCIH *cih = context->mScope->c_cih(false);
    cih->jumpToFrame(cih->getSpriteInstBase()->mCurrentFrame - 1);
    cih->getSpriteInstBase()->mPlaying = 0;
}

// Popping the last value also lets go of the values whose release waited.
void AptActionInterpreter::_FunctionAptActionPop(AptActionInterpreter *interp, LocalContextT *context)
{
    int size = interp->mStack.GetSize();
    if (size > interp->mStackFloor)
        interp->stackPop();
    if (size == 1 && gpValuesToRelease->GetNumValues())
        gpValuesToRelease->ReleaseValues();
}

#ifdef NON_MATCHING
// 58 of 59 words: the inlined isUndefined gives sra, andi, xori in the game (as its own
// out-of-line copy at 0x3ACE70 does) and sra, xori, andi here. Tried: !, == 0, != 1, a bool
// cast and an int local at the call; isUndefined as !, == 0, & 1 == 0, ^ 1 and through the
// Wii's getIsDefined.
// BUG: object is read uninitialised when the target is neither a clip, an object nor a
// string (valueToObject leaves it alone then).
void AptActionInterpreter::_FunctionAptActionRemoveSprite(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *target = interp->stackAt(0);
    if (!target->isUndefined()) {
        AptValue *object;
        valueToObject(context->mScope, context->mContext, target, &object);
        if (object && object->isCIH(false)) {
            AptCIH *cih = object->c_cih(false);
            cih->mParent->getSpriteInstBase()->mDisplayList.removeClonedObject(cih);
        }
    }
    interp->stackPop();
}
#endif

void AptActionInterpreter::_FunctionAptActionStackSwap(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    interp->stackPopNoDec();
    interp->stackPopNoDec();
    interp->stackPushNoInc(top);
    interp->stackPushNoInc(second);
}

AptValue *AptActionInterpreter::cbCallMethod_ASSetPropFlags(AptValue *object, int argCount)
{
    return gpUndefinedValue;
}

void AptActionInterpreter::_FunctionAptActionReturn(AptActionInterpreter *interp, LocalContextT *context)
{
    context->mReturned = 1;
}

void AptActionInterpreter::_FunctionAptActionEnumerate(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->_doEnumerate(context->mScope, context->mContext);
}
