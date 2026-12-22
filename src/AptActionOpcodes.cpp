// The action handlers whose addresses came from the table runStream indexes by opcode
// (0x49DFF8, Wii: sGlobalTable). The rest are in AptActionInterpreter.cpp.
// The includes are in that file's order, for its reasons.
#define EASTRINGC_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptScriptFunctionBase.h"
#include "AptScriptFunction1.h"
#include "AptScriptFunction2.h"
#include "AptCIH.h"
#include "_Apt.h"
#include "AptArray.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "AptBoolean.h"
#include "AptGlobal.h"
#include "AptAnimation.h"
#include "AptLinker.h"
#include "StringPool.h"
#include "Apt.h"
#include "common/StringFunctions.h"

// An action's operands start at the next multiple of four, and the loader has turned them
// into a struct (resolveStream).
static inline const unsigned char *alignStream(const unsigned char *stream)
{
    return (const unsigned char *)(((unsigned int)stream + 3) & 0xFFFFFFFC);
}

// Values whose release waited are let go when a statement ends with an empty stack.
static inline void releaseWaitingValues(AptActionInterpreter *interp)
{
    if (gpValuesToRelease->GetNumValues() && interp->mStack.GetSize() == 0)
        gpValuesToRelease->ReleaseValues();
}

// Wii: an operand of the push action: a constant of the dictionary, a register's value, or
// the value itself.
inline void AptActionInterpreter::stackPushIndirect(AptValue *value)
{
    AptValue *operand;
    if (value->isLookup())
        operand = mConstants.mItems[value->c_lookup()->mIndex];
    else if (value->isRegister())
        operand = AptScriptFunctionBase::GetRegisterValue(value->c_register()->mIndex);
    else
        operand = value;
    stackPush(operand);
}

// These do nothing in this build.
void AptActionInterpreter::_FunctionAptActionEnd(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionToggleQuality(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionStopSounds(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionStringLessThan(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionMBLength(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionCharToAscii(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionMBSubString(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionMBCharToAscii(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionMBAsciiToChar(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionBitURShift(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionWaitForFrame(AptActionInterpreter *interp, LocalContextT *context)
{
}

void AptActionInterpreter::_FunctionAptActionPlay(AptActionInterpreter *interp, LocalContextT *context)
{
    AptCIH *scope = context->mScope->c_cih(false);
    if (!scope->isUndefined() && !scope->isLevelInst()) {
        if (context->mContext && context->mContext->isCIH(false))
            context->mContext->c_cih(false)->getSpriteInstBase()->mPlaying = 1;
        else if (context->mScope->isCIH(false))
            scope->c_cih(false)->getSpriteInstBase()->mPlaying = 1;
    }
}

void AptActionInterpreter::_FunctionAptActionStop(AptActionInterpreter *interp, LocalContextT *context)
{
    AptCIH *scope = context->mScope->c_cih(false);
    if (!scope->isUndefined() && !scope->isLevelInst() && scope->mCharacterInst)
        scope->c_cih(false)->getSpriteInstBase()->mPlaying = 0;
}

void AptActionInterpreter::_FunctionAptActionStopDragMovie(AptActionInterpreter *interp, LocalContextT *context)
{
    if (gpPool->mDragged)
        gpPool->mDragged->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x124E);
    gpPool->mDragged = gpUndefinedValue;
}

void AptActionInterpreter::_FunctionAptActionGetTimer(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(AptInteger::Create(gnCurTick));
}

void AptActionInterpreter::_FunctionAptActionPushDuplicate(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(interp->stackAt(0));
}

void AptActionInterpreter::_FunctionAptActionEnumerate2(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->_doEnumerate(context->mScope, context->mContext);
}

void AptActionInterpreter::_FunctionAptActionGotoFrame(AptActionInterpreter *interp, LocalContextT *context)
{
    AptCIH *target = 0;
    const int *frame = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(frame + 1);
    if (context->mContext && context->mContext->isCIH(false))
        target = context->mContext->c_cih(false);
    else if (context->mScope->isCIH(false))
        target = context->mScope->c_cih(false);
    if (target) {
        target->jumpToFrame(*frame);
        target->getSpriteInstBase()->mPlaying = 0;
    }
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionStoreRegister(AptActionInterpreter *interp, LocalContextT *context)
{
    const int *index = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(index + 1);
    AptScriptFunctionBase::SetRegisterValue(*index, interp->stackAt(0));
}

void AptActionInterpreter::_FunctionAptActionDefineDictionary(AptActionInterpreter *interp, LocalContextT *context)
{
    const AptConstantPool *pool = (const AptConstantPool *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(pool + 1);
    interp->mConstants = *pool;
}

void AptActionInterpreter::_FunctionAptActionGotoLabel(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **label = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(label + 1);
    EAStringC name(*label);
    AptCIH *target;
    if (context->mContext && context->mContext->isCIH(false))
        target = context->mContext->c_cih(false);
    else
        target = (AptCIH *)context->mScope;
    int frame = target->getSpriteInstBase()->mCharacter->mMovie.labelToFrame(&name);
    if (frame >= 0) {
        target->jumpToFrame(frame);
        target->getSpriteInstBase()->mPlaying = 0;
    }
}

void AptActionInterpreter::_FunctionAptActionWith(AptActionInterpreter *interp, LocalContextT *context)
{
    const int *size = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(size + 1);
    AptValue *value = interp->stackAt(0);
    if (value->isUndefined()) {
        context->mContext = 0;
        context->mStream = (const unsigned char *)*size;
    } else {
        AptValue *object;
        valueToObject(context->mScope, 0, value, &object);
        context->mWithSize = *size;
        context->mContext = object;
        object->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1E0E);
    }
    interp->stackPop();
}

void AptActionInterpreter::_FunctionAptActionPush(AptActionInterpreter *interp, LocalContextT *context)
{
    const AptConstantPool *operands = (const AptConstantPool *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(operands + 1);
    for (int i = 0; i < operands->mCount; i++)
        interp->stackPushIndirect(operands->mItems[i]);
}

void AptActionInterpreter::_FunctionAptActionBranchIfTrue(AptActionInterpreter *interp, LocalContextT *context)
{
    const int *offset = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(offset + 1);
    if (interp->stackAt(0)->toBool() == 1)
        context->mStream += *offset;
    interp->stackPop();
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionBranchIfFalse(AptActionInterpreter *interp, LocalContextT *context)
{
    const int *offset = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(offset + 1);
    if (!interp->stackAt(0)->toBool())
        context->mStream += *offset;
    interp->stackPop();
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionBranchAlways(AptActionInterpreter *interp, LocalContextT *context)
{
    const int *offset = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(offset + 1);
    context->mStream += *offset;
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionPushThis(AptActionInterpreter *interp, LocalContextT *context)
{
    AptString *string = AptString::Create();
    string->mString = *StringPool::GetString(0xA4);
    interp->stackPush(string);
}

void AptActionInterpreter::_FunctionAptActionPushGlobal(AptActionInterpreter *interp, LocalContextT *context)
{
    AptString *string = AptString::Create();
    string->mString = *StringPool::GetString(7);
    interp->stackPush(string);
}

void AptActionInterpreter::_FunctionAptActionPush0(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(AptInteger::Create(0));
}

void AptActionInterpreter::_FunctionAptActionPush1(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(AptInteger::Create(1));
}

void AptActionInterpreter::_FunctionAptActionPushTrue(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(AptBoolean::Create(true));
}

void AptActionInterpreter::_FunctionAptActionPushFalse(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(AptBoolean::Create(false));
}

void AptActionInterpreter::_FunctionAptActionPushNULL(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(gpUndefinedValue);
}

void AptActionInterpreter::_FunctionAptActionPushUndefined(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(gpUndefinedValue);
}

void AptActionInterpreter::_FunctionAptActionPushGlobalVariable(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(gpGlobalGlobalObject);
}

void AptActionInterpreter::_FunctionAptActionCallFuncAndPop(AptActionInterpreter *interp, LocalContextT *context)
{
    _FunctionAptActionCallFunction(interp, context);
    interp->stackPop();
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionCallMethodPop(AptActionInterpreter *interp, LocalContextT *context)
{
    _FunctionAptActionCallMethod(interp, context);
    interp->stackPop();
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionCallFuncSetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    _FunctionAptActionCallFunction(interp, context);
    _FunctionAptActionSetVariable(interp, context);
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionCallMethodSetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    _FunctionAptActionCallMethod(interp, context);
    _FunctionAptActionSetVariable(interp, context);
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionPushThisVariable(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(
        interp->getVariable(context->mScope, context->mContext, StringPool::GetString(0xA4), 1, 1, 0));
}

void AptActionInterpreter::_FunctionAptActionPushZeroSetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->stackPush(AptInteger::Create(0));
    _FunctionAptActionSetVariable(interp, context);
}

void AptActionInterpreter::_FunctionAptActionPushString(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **text = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(text + 1);
    AptString *string = AptString::Create();
    string->mString = EAStringC(*text);
    interp->stackPush(string);
}

void AptActionInterpreter::_FunctionAptActionPushStringGetMember(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **text = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(text + 1);
    AptString *string = AptString::Create();
    string->mString = EAStringC(*text);
    interp->stackPush(string);
    _FunctionAptActionGetMember(interp, context);
}

void AptActionInterpreter::_FunctionAptActionPushStringSetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **text = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(text + 1);
    AptString *string = AptString::Create();
    string->mString = EAStringC(*text);
    interp->stackPush(string);
    _FunctionAptActionSetVariable(interp, context);
}

void AptActionInterpreter::_FunctionAptActionPushStringSetMember(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **text = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(text + 1);
    AptString *string = AptString::Create();
    string->mString = EAStringC(*text);
    interp->stackPush(string);
    _FunctionAptActionSetMember(interp, context);
}

void AptActionInterpreter::_FunctionAptActionPushStringGetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **text = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(text + 1);
    gstrTempString = EAStringC(*text);
    interp->stackPush(interp->getVariable(context->mScope, context->mContext, &gstrTempString, 1, 1, 0));
}

void AptActionInterpreter::_FunctionAptActionPushStringDictByte(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    interp->stackPush(interp->mConstants.mItems[index]);
}

void AptActionInterpreter::_FunctionAptActionPushStringDictWord(AptActionInterpreter *interp, LocalContextT *context)
{
    const unsigned char *stream = context->mStream;
    int low = *stream++;
    int high = *stream++;
    context->mStream = stream;
    interp->stackPush(interp->mConstants.mItems[(unsigned short)(low | high << 8)]);
}

void AptActionInterpreter::_FunctionAptActionStringDictByteGetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    AptValue *name = interp->mConstants.mItems[index];
    interp->stackPush(interp->getVariable(context->mScope, context->mContext, name->c_string()->GetInternalString(),
                                          1, 1, 0));
}

void AptActionInterpreter::_FunctionAptActionStringDictByteGetMember(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    interp->stackPush(interp->mConstants.mItems[index]);
    _FunctionAptActionGetMember(interp, context);
}

void AptActionInterpreter::_FunctionAptActionDictCallFuncPop(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    interp->stackPush(interp->mConstants.mItems[index]);
    _FunctionAptActionCallFunction(interp, context);
    interp->stackPop();
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionDictCallFuncSetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    interp->stackPush(interp->mConstants.mItems[index]);
    _FunctionAptActionCallFunction(interp, context);
    _FunctionAptActionSetVariable(interp, context);
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionDictCallMethodPop(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    interp->stackPush(interp->mConstants.mItems[index]);
    _FunctionAptActionCallMethod(interp, context);
    interp->stackPop();
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionDictCallMethodSetVar(AptActionInterpreter *interp, LocalContextT *context)
{
    int index = *context->mStream++;
    interp->stackPush(interp->mConstants.mItems[index]);
    _FunctionAptActionCallMethod(interp, context);
    _FunctionAptActionSetVariable(interp, context);
    releaseWaitingValues(interp);
}

void AptActionInterpreter::_FunctionAptActionPushFloat(AptActionInterpreter *interp, LocalContextT *context)
{
    union {
        unsigned char bytes[4];
        float value;
    } operand;
    const unsigned char *stream = context->mStream;
    operand.bytes[0] = *stream++;
    operand.bytes[1] = *stream++;
    operand.bytes[2] = *stream++;
    operand.bytes[3] = *stream++;
    context->mStream = stream;
    interp->stackPush(AptFloat::Create(operand.value));
}

void AptActionInterpreter::_FunctionAptActionPushByte(AptActionInterpreter *interp, LocalContextT *context)
{
    int value = *(const signed char *)context->mStream++;
    interp->stackPush(AptInteger::Create(value));
}

void AptActionInterpreter::_FunctionAptActionPushWord(AptActionInterpreter *interp, LocalContextT *context)
{
    const unsigned char *stream = context->mStream;
    int low = *stream++;
    int high = *stream++;
    context->mStream = stream;
    interp->stackPush(AptInteger::Create((short)(low | high << 8)));
}

void AptActionInterpreter::_FunctionAptActionPushDWord(AptActionInterpreter *interp, LocalContextT *context)
{
    volatile int value; // read back from memory: the bytes are stored through a pointer
    unsigned char *bytes = (unsigned char *)&value;
    const unsigned char *stream = context->mStream;
    bytes[0] = *stream++;
    bytes[1] = *stream++;
    bytes[2] = *stream++;
    bytes[3] = *stream++;
    context->mStream = stream;
    interp->stackPush(AptInteger::Create(value));
}

void AptActionInterpreter::_FunctionAptActionThrow(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->throwValue(interp->stackAt(0));
    interp->stackPop();
}
