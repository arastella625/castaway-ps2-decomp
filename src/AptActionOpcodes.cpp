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

extern "C" long strtol(const char *text, char **end, int base); // 0x480E50
// The C library's character classes (0x509428), as its isdigit macro reads them.
extern "C" const char _ctype_[];
#define isdigit(c) ((_ctype_ + 1)[(int)(c)] & 4)

extern unsigned int AptRand(); // 0x3A38A0

// Wii: AptAction_TryCatchFinallyBlock, the loaded form of an ActionTry record. The blocks
// follow it. The field names are ours, the methods' are the Wii's.
struct AptAction_TryCatchFinallyBlock {
    int mTrySize;                 // 0x00
    int mCatchSize;               // 0x04
    int mFinallySize;             // 0x08
    unsigned char mFlags;         // 0x0C: bit 0 has a catch block, bit 1 a finally block, bit 2
                                  // the caught value goes to mRegister, not to mName
    u8 pad_0xD[0x2];
    unsigned char mRegister; // 0x0F
    const char *mName;       // 0x10

    const unsigned char *getTryBlockBase() const { return (const unsigned char *)(this + 1); }
    const unsigned char *getCatchBlockBase() const { return (const unsigned char *)(this + 1) + mTrySize; }
    const unsigned char *getFinallyBlockBase() const
    {
        return (const unsigned char *)(this + 1) + mTrySize + mCatchSize;
    }
    int hasCatchBlock() const { return mFlags & 1; }
    int hasFinallyBlock() const { return (mFlags >> 1) & 1; }
    int putCaughtObjectInRegister() const { return (mFlags >> 2) & 1; }
};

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
    const unsigned char **end = (const unsigned char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(end + 1);
    AptValue *value = interp->stackAt(0);
    if (value->isUndefined()) {
        context->mContext = 0;
        context->mStream = *end;
    } else {
        AptValue *object;
        valueToObject(context->mScope, 0, value, &object);
        context->mWithEnd = *end;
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
    if (interp->stackAt(0)->toBool() == true)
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

// The operators work on the two values on top of the stack: second op top. Two integers stay
// integers; anything else is compared or added as floats. From Flash 7 on an undefined
// operand gives undefined.
void AptActionInterpreter::_FunctionAptActionAdd(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger())
            result = AptInteger::Create(top->c_integer()->GetInt() + second->c_integer()->GetInt());
        else
            result = AptFloat::Create(top->toFloat() + second->toFloat());
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionMultiply(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger())
            result = AptInteger::Create(top->c_integer()->GetInt() * second->c_integer()->GetInt());
        else
            result = AptFloat::Create(top->toFloat() * second->toFloat());
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionDivide(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        float divisor = top->toFloat();
        float dividend = second->toFloat();
        if (divisor == 0.0f)
            result = gpUndefinedValue;
        else
            result = AptFloat::Create(dividend / divisor);
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionEquals(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger())
            result = AptBoolean::Create(top->c_integer()->GetInt() == second->c_integer()->GetInt());
        else
            result = AptBoolean::Create(fabsf(top->toFloat() - second->toFloat()) < 0.001);
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionLessThan(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger())
            result = AptBoolean::Create(top->c_integer()->GetInt() > second->c_integer()->GetInt());
        else
            result = AptBoolean::Create(top->toFloat() > second->toFloat());
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionAnd(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger()) {
            int left = top->c_integer()->GetInt();
            int right = second->c_integer()->GetInt();
            result = AptBoolean::Create(left && right);
        } else {
            float left = top->toFloat();
            float right = second->toFloat();
            result = AptBoolean::Create(left != 0.0f && right != 0.0f);
        }
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionOr(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger()) {
            int left = top->c_integer()->GetInt();
            int right = second->c_integer()->GetInt();
            result = AptBoolean::Create(left || right);
        } else {
            float left = top->toFloat();
            float right = second->toFloat();
            result = AptBoolean::Create(left != 0.0f || right != 0.0f);
        }
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionNot(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *result = AptBoolean::Create(!interp->stackAt(0)->toBool());
    interp->stackPop();
    interp->stackPush(result);
}

// Two undefined operands are equal, one gives undefined (from Flash 7 on).
void AptActionInterpreter::_FunctionAptActionStringEquals(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    int count = 0;
    if (AptGetSwfVersion() == 7) {
        if (top->isUndefined())
            count = 1;
        if (second->isUndefined())
            count++;
        switch (count) {
        case 0:
            break;
        case 1:
            result = gpUndefinedValue;
            break;
        case 2:
            result = AptBoolean::Create(true);
            break;
        }
    }
    if (!result) {
        EAStringC topText;
        EAStringC secondText;
        top->toString(topText);
        second->toString(secondText);
        if (topText.EqualsInline(secondText))
            count = 1;
        result = AptBoolean::Create(count != 0);
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionStringLength(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    EAStringC text;
    value->toString(text);
    AptValue *result = AptInteger::Create(text.Size());
    interp->stackPop(1);
    interp->stackPush(result);
}

// Before SetTarget, as in the game: its strings follow the 0.001 of Equals there.
// Wii: tellTarget by name: an empty name goes back to no target.
void AptActionInterpreter::_FunctionAptActionSetTarget2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    EAStringC name;
    nameValue->toString(name);
    if (name.Size() == 0) {
        if (context->mContext)
            context->mContext->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x10e3);
        context->mContext = 0;
    } else {
        AptValue *target = getObject(context->mScope, context->mContext, &name);
        context->mWithEnd = 0;
        context->mContext = target;
        target->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x10ed);
    }
    interp->stackPop();
}

void AptActionInterpreter::_FunctionAptActionRandom(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *limit = interp->stackAt(0);
    AptValue *result = AptInteger::Create(limit->isUndefined() ? 0 : AptRand() % limit->toInteger());
    interp->stackPop();
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionAsciiToChar(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *code = interp->stackAt(0);
    if (!code->isUndefined()) {
        AptString *result = AptString::Create();
        result->mString = EAStringC(code->toInteger(), 1);
        interp->stackPop();
        interp->stackPush(result);
    } else {
        interp->stackPop();
        interp->stackPush(gpUndefinedValue);
    }
}

// "number", "boolean", "string", "object", "movieclip", "null", "function" or "undefined".
void AptActionInterpreter::_FunctionAptActionTypeOf(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptString *result = AptString::Create();
    if (value->getIsDefined()) {
        if (value->isInteger() || value->isFloat())
            result->cpy(StringPool::GetString(0x63)->c_str());
        else if (value->isBoolean())
            result->cpy(StringPool::GetString(0x27)->c_str());
        else if (value->isString())
            result->cpy(StringPool::GetString(0x9D)->c_str());
        else if (value->isObject() || value->isArray())
            result->cpy(StringPool::GetString(0x64)->c_str());
        else if (value->isCIH(false)) {
            if (value->c_cih(false)->isSpriteInst(false) || value->c_cih(false)->isAnimationInst(false))
                result->cpy(StringPool::GetString(0x5E)->c_str());
            else if (value->c_cih(false)->isLevelInst())
                result->cpy(StringPool::GetString(0xA9)->c_str());
            else
                result->cpy(StringPool::GetString(0x64)->c_str());
        } else if (value->isNone())
            result->cpy(StringPool::GetString(0x62)->c_str());
        else if (value->isUndefined())
            result->cpy(StringPool::GetString(0xA9)->c_str());
        else if (value->isScriptFunction() || value->isNativeFunction())
            result->cpy(StringPool::GetString(0x37)->c_str());
    } else {
        result->cpy(StringPool::GetString(0xA9)->c_str());
    }
    interp->stackPop();
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionBitAnd(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        int operand = top->toInteger();
        result = AptInteger::Create(operand & second->toInteger());
    }
    interp->stackPopAndPush(2, result);
}

void AptActionInterpreter::_FunctionAptActionBitOr(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        int operand = top->toInteger();
        result = AptInteger::Create(operand | second->toInteger());
    }
    interp->stackPopAndPush(2, result);
}

void AptActionInterpreter::_FunctionAptActionBitXor(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        int operand = top->toInteger();
        result = AptInteger::Create(operand ^ second->toInteger());
    }
    interp->stackPopAndPush(2, result);
}

void AptActionInterpreter::_FunctionAptActionBitLShift(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (second->isUndefined() || top->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        int count = top->toInteger();
        result = AptInteger::Create(second->toInteger() << count);
    }
    interp->stackPopAndPush(2, result);
}

void AptActionInterpreter::_FunctionAptActionBitRShift(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (second->isUndefined() || top->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        int count = top->toInteger();
        result = AptInteger::Create(second->toInteger() >> count);
    }
    interp->stackPopAndPush(2, result);
}

// An empty path goes back to no target; each ".." goes one clip up.
void AptActionInterpreter::_FunctionAptActionSetTarget(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **path = (const char **)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(path + 1);
    if (!**path) {
        if (context->mContext)
            context->mContext->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1D96);
        context->mContext = 0;
    } else {
        EAStringC name(*path);
        AptValue *target;
        const char *text = *path;
        if (*text == '.' || *text == '/') {
            AptCIH *cih = context->mScope->c_cih(false);
            const char *up = text;
            while (up[0] == '.' && up[1] == '.' && cih->mParent) {
                cih = cih->mParent;
                up += 2;
            }
            target = cih;
        } else {
            name.TrimRight("/");
            target = getObject(context->mScope, 0, &name);
        }
        context->mWithEnd = 0;
        context->mContext = target;
        target->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1DB5);
    }
}

// A command to the game, a movie file (its name without ".swf"), or "" to unload the target.
void AptActionInterpreter::_FunctionAptActionGetUrl(AptActionInterpreter *interp, LocalContextT *context)
{
    const char **operands = (const char **)alignStream(context->mStream); // the url, the target
    context->mStream = (const unsigned char *)(operands + 2);
    if (interp->isFSCommand(operands[0])) {
        interp->doFSCommand(operands[0], operands[1]);
    } else {
        char url[1024];
        strcpy(url, operands[0]);
        int length = strlen(url);
        if ((url[length - 1] == 'f' || url[length - 1] == 'F') && (url[length - 2] == 'w' || url[length - 2] == 'W')
            && (url[length - 3] == 's' || url[length - 3] == 'S') && url[length - 4] == '.') {
            url[length - 4] = 0;
            gpLinker->Load(EAStringC(url), EAStringC(operands[1]));
        } else if (length == 0) {
            gpLinker->Load(EAStringC(""), EAStringC(operands[1]));
        }
    }
}

// The same with the target and url from the stack: a movie is loaded into the target, anything
// else is read as variables.
void AptActionInterpreter::_FunctionAptActionGetUrl2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *targetValue = interp->stackAt(0);
    AptValue *urlValue = interp->stackAt(1);
    EAStringC target;
    EAStringC url;
    urlValue->toString(url);
    if (interp->isFSCommand(url.c_str())) {
        targetValue->toString(target);
        interp->doFSCommand(url.c_str(), target.c_str());
    } else {
        int length = url.Size();
        EAStringC movie;
        if (length == 0 || ((url[length - 1] == 'f' || url[length - 1] == 'F') && (url[length - 2] == 'w' || url[length - 2] == 'W')
            && (url[length - 3] == 's' || url[length - 3] == 'S') && url[length - 4] == '.')) {
            targetValue->toString(target);
            movie = url;
            if ((int)movie.Size() >= 4)
                movie.Delete(movie.Size() - 4, 4);
            AptValue *clip = interp->getVariable(context->mScope, context->mContext, &target, 1, 1, 0);
            if (clip->isCIH(false))
                getName(clip->c_cih(false), target);
            interp->stackPop(2);
            gpLinker->Load(movie, EAStringC(target));
            return;
        }
        AptValue *object;
        if (targetValue->isString())
            object = interp->getVariable(context->mScope, context->mContext, targetValue->c_string()->GetInternalString(), 1, 1, 0);
        else
            object = targetValue;
        interp->loadVariables(object, context->mContext, &url);
    }
    interp->stackPop(2);
}

// A function with a name becomes a variable; one without stays on the stack.
void AptActionInterpreter::_FunctionAptActionDefineFunction(AptActionInterpreter *interp, LocalContextT *context)
{
    AptAction_DefineFunction *definition = (AptAction_DefineFunction *)alignStream(context->mStream);
    context->mStream = definition->mByteCode;
    context->mStream += definition->mByteCodeSize;
    definition->mConstantPool = interp->mConstants;
    EAStringC name(definition->mName);
    AptCIH *scope = context->mScope->c_cih(false);
    AptValue *function = new AptScriptFunction1(interp->mFunction, definition, scope);
    if (!*definition->mName) {
        interp->stackPush(function);
    } else {
        name = EAStringC(definition->mName);
        interp->setVariable(context->mScope, context->mContext, &name, function, 1, 1, 0);
    }
}

void AptActionInterpreter::_FunctionAptActionDefineFunction2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptAction_DefineFunction2 *definition = (AptAction_DefineFunction2 *)alignStream(context->mStream);
    context->mStream = definition->mByteCode;
    context->mStream += definition->mByteCodeSize;
    definition->mConstantPool = interp->mConstants;
    AptCIH *scope = context->mScope->c_cih(false);
    AptValue *function = new AptScriptFunction2(interp->mFunction, definition, scope);
    if (!*definition->mName) {
        interp->stackPush(function);
    } else {
        EAStringC name(definition->mName);
        interp->setVariable(context->mScope, context->mContext, &name, function, 1, 1, 0);
    }
}

// Runs a frame's actions without going there.
void AptActionInterpreter::_FunctionAptActionCallFrame(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    int frame = -1;
    if (value->isString()) {
        EAStringC label;
        AptValue *object;
        getContext(context->mScope, context->mContext, value->c_string()->GetInternalString(), &object, label);
        frame = object->c_cih(false)->mCharacterInst->mCharacter->mMovie.labelToFrame(&label);
    } else if (value->isInteger()) {
        frame = value->toInteger();
    }
    interp->stackPop();
    if (frame != -1) {
        AptCIH *scope = context->mScope->c_cih(false);
        scope->mCharacterInst->mCharacter->mMovie.runFrameActions(scope, frame);
    }
}

void AptActionInterpreter::_FunctionAptActionGotoFrame2(AptActionInterpreter *interp, LocalContextT *context)
{
    const int *play = (const int *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(play + 1);
    AptValue *value = interp->stackAt(0);
    AptCIH *target = 0;
    if (context->mContext && context->mContext->isCIH(false))
        target = context->mContext->c_cih(false);
    else if (context->mScope->isCIH(false))
        target = context->mScope->c_cih(false);
    int frame = -1;
    if (value->isString()) {
        EAStringC label;
        AptValue *object;
        getContext(context->mScope, context->mContext, value->c_string()->GetInternalString(), &object, label);
        if (object->isCIH(false) && object->c_cih(false)->isSpriteInstBase(false))
            frame = object->c_cih(false)->getSpriteInstBase()->mCharacter->mMovie.labelToFrame(&label);
    } else if (value->isInteger()) {
        frame = value->toInteger();
    }
    if (frame != -1) {
        target->jumpToFrame(frame);
        target->getSpriteInstBase()->mPlaying = *play ? 1 : 0;
    }
    interp->stackPop();
}

// new object.name(args...). The object stays counted until the new one is made.
void AptActionInterpreter::_FunctionAptActionNewMethod(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    AptValue *object = interp->stackAt(1);
    AptValue *countValue = interp->stackAt(2);
    EAStringC name;
    nameValue->toString(name);
    int count = countValue->toInteger();
    interp->stackPop();
    interp->stackPopNoDec();
    interp->stackPop();
    AptValue *result = interp->_createObject(object, context->mContext, &name, count, true);
    object->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1AD2);
    if (result) {
        interp->stackPush(result);
        result->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1AD8);
    } else {
        interp->stackPush(gpUndefinedValue);
    }
}

// Whether value was made by type or by something that extends or implements it.
bool AptActionInterpreter::isObjectOfType(AptValue *value, AptValue *type)
{
    bool result = false;
    if (value->ContainsNativeHashVirtual() && type->ContainsNativeHashVirtual()) {
        AptValue *prototype = type->GetNativeHashVirtual()->GetPrototype();
        if (value->isCIH(false)) {
            AptValue *proto = value->GetNativeHashVirtual()->Get__Proto__();
            while (proto) {
                if (proto == prototype)
                    result = true;
                proto = proto->GetNativeHashVirtual()->Get__Proto__();
            }
        } else if (value->c_object()->DoesImplementObject(prototype)) {
            result = true;
        }
    } else if (!value->isScriptFunction() && !value->isObject() && value->getVtblIndex() == type->getVtblIndex()) {
        result = true;
    }
    return result;
}

// BUG?: the top of the stack is passed as the value and the one below as the type.
void AptActionInterpreter::_FunctionAptActionInstanceOf(AptActionInterpreter *interp, LocalContextT *context)
{
    if (interp->mStack.GetSize() < 2) {
        interp->stackPopAndPush(interp->mStack.GetSize(), gpUndefinedValue);
    } else {
        AptValue *type = interp->stackAt(0);
        AptValue *value = interp->stackAt(1);
        interp->stackPopAndPush(2, AptBoolean::Create(isObjectOfType(type, value)));
    }
}

void AptActionInterpreter::_FunctionAptActionCastOp(AptActionInterpreter *interp, LocalContextT *context)
{
    if (interp->mStack.GetSize() < 2) {
        interp->stackPopAndPush(interp->mStack.GetSize(), gpUndefinedValue);
    } else {
        AptValue *object = interp->stackAt(0);
        AptValue *type = interp->stackAt(1);
        if (isObjectOfType(object, type)) {
            interp->stackPopAndPush(2, object);
        } else {
            interp->stackPop(2);
            interp->stackPushNoInc(gpUndefinedValue);
        }
    }
}

// class sub extends super: sub's prototype gets super's as its __proto__.
void AptActionInterpreter::_FunctionAptActionExtends(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *super = interp->stackAt(0);
    AptValue *sub = interp->stackAt(1);
    if (super->ContainsNativeHashVirtual() && sub->isScriptFunction()) {
        AptNativeHash *superHash = super->GetNativeHashVirtual();
        AptNativeHash *subHash = sub->GetNativeHashVirtual();
        AptValue *superPrototype = superHash->GetPrototype();
        AptValue *subPrototype = subHash->GetPrototype();
        if (!superPrototype) {
            superPrototype = new AptPrototype;
            superHash->SetPrototype(superPrototype);
        }
        if (!subPrototype) {
            subPrototype = new AptPrototype;
            subHash->SetPrototype(subPrototype);
        }
        subPrototype->c_prototype()->SetSuperConstructor(super);
        super->setHasClass(1);
        sub->setHasClass(1);
        subPrototype->GetNativeHashVirtual()->Set__Proto__(superPrototype);
    }
    interp->stackPop(2);
}

// class type implements: an array of the interfaces' prototypes in a member of type.
void AptActionInterpreter::_FunctionAptActionImplementsOp(AptActionInterpreter *interp, LocalContextT *context)
{
    EAStringC unused;
    AptValue *type = interp->stackAt(0);
    int count = interp->stackAt(1)->toInteger();
    if (!type->isScriptFunction() && !type->isNativeFunction()) {
        interp->stackPop(count + 2);
        return;
    }
    AptArray *interfaces = new AptArray;
    for (int i = 0; i < count; i++) {
        AptNativeHash *hash = interp->stackAt(i + 2)->GetNativeHashVirtual();
        AptValue *prototype = hash->GetPrototype();
        if (!prototype) {
            prototype = new AptPrototype;
            hash->SetPrototype(prototype);
        }
        interfaces->set(i, prototype);
    }
    if (type->GetNativeHashVirtual()) {
        EAStringC name("__INTERFACES__");
        type->GetNativeHashVirtual()->Set(&name, interfaces);
    }
    interp->stackPop(count + 2);
}

// A value thrown in the try block goes to the catch block's register or variable; one thrown
// and not caught waits while the finally block runs. The stack goes back to its old size.
void AptActionInterpreter::_FunctionAptActionTry(AptActionInterpreter *interp, LocalContextT *context)
{
    unsigned int size = interp->mStack.GetSize();
    const AptAction_TryCatchFinallyBlock *block
        = (const AptAction_TryCatchFinallyBlock *)alignStream(context->mStream);
    context->mStream = (const unsigned char *)(block + 1);
    context->mStream += block->mTrySize;
    context->mStream += block->mCatchSize;
    context->mStream += block->mFinallySize;
    interp->runStream(block->getTryBlockBase(), context->mScope->c_cih(false), block->mTrySize, context->mAnimation);
    if (interp->hasThrownValue() && block->hasCatchBlock()) {
        AptValue *thrown = interp->getThrownValue();
        if (block->putCaughtObjectInRegister()) {
            AptScriptFunctionBase::SetRegisterValue(block->mRegister, thrown);
        } else {
            EAStringC name(block->mName);
            if (interp->mFunction)
                interp->mFunction->SetInLocalScope(&name, thrown);
            else
                interp->setVariable(context->mScope, 0, &name, thrown, 1, 1, 0);
        }
        interp->clearThrownValue();
        interp->runStream(block->getCatchBlockBase(), context->mScope->c_cih(false), block->mCatchSize,
                          context->mAnimation);
    }
    if (block->hasFinallyBlock()) {
        AptValue *thrown = interp->getThrownValue();
        if (thrown) {
            thrown->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x25E5);
            interp->clearThrownValue();
        }
        interp->runStream(block->getFinallyBlockBase(), context->mScope->c_cih(false), block->mFinallySize,
                          context->mAnimation);
        if (thrown && !interp->hasThrownValue()) {
            interp->throwValue(thrown);
            thrown->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x25EF);
        }
    }
    unsigned int left = interp->mStack.GetSize();
    if (left > size)
        interp->mStack.Pop(left - size);
}

// Wii: _isNaN(AptValue *), a function there; inlined on PS2. A string is a number when it is
// 0x followed by hexadecimal digits, or an optional sign, digits, one point and an exponent.
static inline bool _isNaN(AptValue *value)
{
    if (value->isInteger() || value->isFloat())
        return false;
    if (value->isString()) {
        EAStringC text;
        value->toString(text);
        if (text.Size() == 0)
            return true;
        if (text[0] == '0' && (int)text.Size() > 2 && text[1] == 'x') {
            char *end;
            strtol(text.c_str(), &end, 16);
            if (!*end)
                return false;
        }
        int hasPoint = 0;
        char last = text[text.Size() - 1];
        if (last != '-' && last != '+' && last != 'e' && last != '.' && !isdigit(last))
            return true;
        int i;
        if (text[0] == '.' || text[0] == '-' || text[0] == '+' || isdigit(text[0]))
            i = 1;
        else
            return true;
        for (; i < (int)text.Size(); i++) {
            if (text[i] == '.' && !hasPoint) {
                hasPoint = 1;
            } else if (text[i] == 'e' && i != 1) {
                if (i == 2 && (text[0] == '+' || text[0] == '-'))
                    return true;
                if (i + 1 < (int)text.Size()) {
                    if (text[i + 1] == '-' || text[i + 1] == '+' || isdigit(text[i + 1]))
                        i++;
                    else
                        return true;
                }
            } else if (!isdigit(text[i])) {
                return true;
            }
        }
        return false;
    }
    if (value->isUndefined() || value->isNone())
        return AptGetSwfVersion() == 7;
    return true;
}

// The global setInterval(function, milliseconds, args...) or setInterval(object, method,
// milliseconds, args...): takes the first free timer and returns its index.
// BUG?: with no free timer the index is one past the last timer.
AptValue *AptActionInterpreter::cbCallMethod_setInterval(AptValue *object, int argCount)
{
    AptValue *function = gAptActionInterpreter.stackAt(0);
    AptValue *interval = gAptActionInterpreter.stackAt(1);
    int params = 2;
    if (function->isUndefined())
        return AptInteger::Create(0);
    int i;
    for (i = 0; i < gpPool->GetMaxIntervalTimers(); i++) {
        if (gpPool->mTimers[i].mId == 0) {
            gpPool->mTimerCount++;
            gpPool->mTimers[i].mId = 1;
            gpPool->mTimers[i].mThis = gpUndefinedValue;
            if (!function->isScriptFunction() && !function->isNativeFunction()) {
                AptValue *owner = function;
                interval = gAptActionInterpreter.stackAt(2);
                AptString *name = (AptString *)gAptActionInterpreter.stackAt(1);
                function = function->findChild(name->GetInternalString(), 0);
                if (!function)
                    function = object->findChild(name->GetInternalString(), 0);
                params = 3;
                gpPool->mTimers[i].mThis = owner;
            }
            gpPool->mTimers[i].mFunction = function;
            gpPool->mTimers[i].mFunction->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x567);
            gpPool->mTimers[i].mInterval = interval->toFloat();
            gpPool->mTimers[i].mRemaining = gpPool->mTimers[i].mInterval;
            if (argCount > params) {
                for (int j = 0; j < argCount - params; j++)
                    gpPool->mTimers[i].mParams.push(gAptActionInterpreter.stackAt(j + params));
            }
            break;
        }
    }
    return AptInteger::Create(i);
}

AptValue *AptActionInterpreter::cbCallMethod_clearInterval(AptValue *object, int argCount)
{
    AptValue *value = gAptActionInterpreter.stackAt(0);
    if (!value->isUndefined()) {
        int timer = value->toInteger();
        if (gpPool->mTimers[timer].mId) {
            gpPool->mTimers[timer].mFunction->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x589);
            gpPool->mTimers[timer].mId = 0;
            gpPool->mTimers[timer].cleanParams();
            gpPool->mTimerCount--;
        }
    }
    return gpUndefinedValue;
}

AptValue *AptActionInterpreter::cbCallMethod_isNaN(AptValue *object, int argCount)
{
    if (argCount == 0)
        return AptBoolean::Create(true);
    return AptBoolean::Create(_isNaN(gAptActionInterpreter.stackAt(0)));
}

// A script's Boolean(value): objects are true, and other values as they convert to a number.
AptValue *AptActionInterpreter::cbCallMethod_boolean(AptValue *object, int argCount)
{
    if (argCount == 0)
        return gpUndefinedValue;
    AptValue *value = gAptActionInterpreter.stackAt(0);
    if (value->isCIH(false) || value->isObject())
        return AptBoolean::Create(true);
    if (value == gpUndefinedValue)
        return AptBoolean::Create(false);
    if (!value->isFloat() && !value->isInteger()) {
        if (!_isNaN(value) && value->toFloat() != 0.0f)
            return AptBoolean::Create(true);
        return AptBoolean::Create(false);
    }
    if (value->isBoolean())
        return AptBoolean::Create(((AptBoolean *)value)->mValue);
    if (value->isFloat() || value->isInteger()) {
        if (value->toFloat() != 0.0f)
            return AptBoolean::Create(true);
        return AptBoolean::Create(false);
    }
    return AptBoolean::Create(false);
}

// Runs a stream of actions: up to an end action when length is -1, else length bytes. A
// thrown value stops it. A stream with a length is a function's body, so it leaves a value
// on the stack, the undefined value when nothing was returned.
const unsigned char *AptActionInterpreter::runStream(const unsigned char *stream, AptCIH *cih, int length,
                                                     AptCharacterInst *animation)
{
    if (length == -1)
        mContexts.push(cih);
    LocalContextT context;
    context.mScope = cih;
    context.mContext = 0;
    context.mStream = stream;
    context.mWithEnd = 0;
    context.mGlobal = getVariable(cih, 0, StringPool::GetString(0xA0), 1, 1, 0);
    context.mReturned = 0;
    context.mAnimation = animation;
    int floor = mStackFloor;
    mStackFloor = mStack.GetSize();
    while (!hasThrownValue()) {
        if (context.mWithEnd && context.mStream == context.mWithEnd) {
            context.mContext->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0xBA7);
            context.mContext = 0;
            context.mWithEnd = 0;
        }
        int opcode = *context.mStream++;
        if (context.mReturned)
            break;
        if (length >= 0 && context.mStream - stream > length) {
            stackPush(gpUndefinedValue);
            break;
        }
        if (opcode == 0) {
            if (length >= 0)
                stackPush(gpUndefinedValue);
            break;
        }
        sGlobalTable[opcode](this, &context);
    }
    int count = mStack.GetSize();
    if (length >= 0 && count > mStackFloor)
        mStack.Pop(count - mStackFloor - 1);
    else if (count > mStackFloor)
        mStack.Pop(count - mStackFloor);
    mStackFloor = floor;
    if (length == -1)
        mContexts.pop();
    int idle = 0;
    if (mStack.GetSize() == 0)
        idle = 1;
    else if (mStack.GetSize() == 1 && mStack.At(0) == gpUndefinedValue)
        idle = 1;
    if (idle && gpValuesToRelease->GetNumValues())
        gpValuesToRelease->ReleaseValues();
    return context.mStream;
}

// "+": joins when either is a string, adds otherwise. From Flash 7 on an undefined operand
// is the text "undefined" in the first case and gives undefined in the second.
void AptActionInterpreter::_FunctionAptActionAdd2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    int version = AptGetSwfVersion();
    if (top->isString() || second->isString()) {
        if (version == 7) {
            if (top->isUndefined()) {
                top = AptString::Create();
                top->c_string()->cpy(StringPool::GetString(0xA9)->c_str());
            }
            if (second->isUndefined()) {
                second = AptString::Create();
                second->c_string()->cpy(StringPool::GetString(0xA9)->c_str());
            }
        }
        AptValue *result = _concatAsStrings(top, second);
        interp->stackPop(2);
        interp->stackPush(result);
    } else if ((top->isInteger() || second->isInteger()) && !top->isFloat() && !second->isFloat()) {
        if (version == 7 && (top->isUndefined() || second->isUndefined())) {
            interp->stackPop(2);
            interp->stackPush(gpUndefinedValue);
        } else {
            int left = top->toInteger();
            int right = second->toInteger();
            interp->stackPop(2);
            interp->stackPush(AptInteger::Create(left + right));
        }
    } else {
        if (version == 7 && (top->isUndefined() || second->isUndefined())) {
            interp->stackPop(2);
            interp->stackPush(gpUndefinedValue);
        } else {
            float left = top->toFloat();
            float right = second->toFloat();
            interp->stackPop(2);
            interp->stackPush(AptFloat::Create(left + right));
        }
    }
}

#ifdef NON_MATCHING
// Parked: 37 of 1226 words differ, all of them which of $s6, $s7 and $fp holds which address.
// Tried: the text comparison in its own local, both forms of the
// inlined operator==, the results in locals before the push, bool flags, a nested last test.
// "==", with Flash's conversions: a number and a string compare as numbers when the string is
// one, as text otherwise.
void AptActionInterpreter::_FunctionAptActionEquals2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    int equal = 0;
    if (top->getVtblIndex() == 0x13)
        top = gpUndefinedValue;
    if (second->getVtblIndex() == 0x13)
        second = gpUndefinedValue;
    if (AptGetSwfVersion() == 7) {
        if (top->isUndefined())
            equal = 1;
        if (second->isUndefined())
            equal++;
        if (equal > 0) {
            interp->stackPop(2);
            interp->stackPush(AptBoolean::Create(equal == 2));
            return;
        }
    }
    if (((top->isInteger() || top->isFloat() || top->isBoolean() || top->isString())
         && (second->isInteger() || second->isFloat() || second->isBoolean() || second->isString()))
        || top->getVtblIndex() == second->getVtblIndex()) {
        if (top->isUndefined()) {
            equal = 1;
        } else if (top->isInteger() && second->isInteger()) {
            equal = top->toInteger() == second->toInteger();
        } else if (top->isFloat() && second->isFloat()) {
            equal = top->toFloat() == second->toFloat();
        } else if (top->isString() && second->isString()) {
            if (second->c_string()->GetInternalString()->EqualInline(*top->c_string()->GetInternalString()))
                equal = 1;
        } else if (((top->isInteger() || top->isFloat()) && !_isNaN(second))
                   || ((second->isInteger() || second->isFloat()) && !_isNaN(top))) {
            int topHasPoint = 0;
            int secondHasPoint = 0;
            if ((top->isString() || top->isFloat())
                && (top->isFloat() || top->c_string()->GetInternalString()->Find('.', 0) != -1))
                topHasPoint = 1;
            if ((second->isString() || second->isFloat())
                && (second->isFloat() || second->c_string()->GetInternalString()->Find('.', 0) != -1))
                secondHasPoint = 1;
            if (top->isInteger()) {
                int number = top->toInteger();
                if (secondHasPoint)
                    equal = fabsf(number - second->toFloat()) < 0.001f;
                else
                    equal = number == second->toInteger();
            } else if (second->isInteger()) {
                int number = second->toInteger();
                if (topHasPoint)
                    equal = fabsf(top->toFloat() - number) < 0.001f;
                else
                    equal = top->toInteger() == number;
            } else {
                equal = fabsf(top->toFloat() - second->toFloat()) < 0.001f;
            }
        } else if (top->isString() && !second->isBoolean()) {
            EAStringC topText;
            EAStringC secondText;
            top->toString(topText);
            second->toString(secondText);
            int same = topText.EqualsInline(secondText);
            equal = same;
        } else if (top->isBoolean() && !second->isString()) {
            equal = top->toInteger() == second->toInteger();
        } else {
            equal = top == second;
        }
    } else if (top->isUndefined() && second->isUndefined()) {
        equal = 1;
    }
    interp->stackPop(2);
    interp->stackPush(AptBoolean::Create(equal != 0));
}
#endif

// object.name(args...). An undefined name is super(...), and a function's own apply and call
// change the object. The objects whose methods run are kept in mThisStack, so the parts of
// one are not taken for new ones.
void AptActionInterpreter::_FunctionAptActionCallMethod(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    AptValue *object = interp->stackAt(1);
    AptValue *countValue = interp->stackAt(2);
    int count = countValue->toInteger();
    AptValue *thisValue = object;
    EAStringC name;
    int pushed = 0;
    AptValue *function = 0;
    if (nameValue == gpUndefinedValue) {
        name = EAStringC("super");
        if (object->isPrototype())
            function = object->c_prototype()->mSuperConstructor;
        else
            function = object;
    } else {
        nameValue->toString(name);
    }
    if (!object->isUndefined()) {
        interp->mContexts.push(context->mScope);
        interp->stackPop();
        interp->stackPopNoDec();
        interp->stackPopNoDec();
        if (!function || function == gpUndefinedValue)
            function = interp->getVariable(object, 0, &name, 1, 1, 0);
        if ((!function || function->isUndefined()) && (name.EqualNoCase("apply") || name.EqualNoCase("call"))) {
            function = object;
            if (countValue->isInteger() || countValue->isFloat()) {
                if (count > 0) {
                    AptValue *value = interp->stackAt(0);
                    if (!value || value->isUndefined())
                        thisValue = gpUndefinedValue;
                    else
                        thisValue = value;
                    interp->stackPop();
                    count--;
                } else {
                    thisValue = gpUndefinedValue;
                }
            } else {
                thisValue = countValue;
                count = interp->stackAt(0)->toInteger();
                if (count > 1) {
                    AptValue *value = interp->stackAt(1);
                    if (value && !value->isUndefined())
                        thisValue = value;
                    interp->stackPop();
                    count--;
                }
                interp->stackPop();
            }
            if (name.EqualNoCase("apply")) {
                AptValue *arguments = interp->stackAt(0);
                if (arguments->isArray()) {
                    interp->stackPop();
                    AptArray *array = arguments->c_array();
                    int last = array->length() - 1;
                    count += last;
                    for (int i = last; i >= 0; i--)
                        interp->stackPush(array->GetAt(i));
                }
            }
        }
        if (thisValue->getHasClass()) {
            int isNew = 1;
            AptValue *self = thisValue;
            if (interp->mThisStack.size() == 0) {
                if (thisValue == context->mGlobal) {
                    EAStringC thisName("this");
                    self = interp->getVariable(context->mScope, 0, &thisName, 1, 1, 0);
                }
            } else if (interp->mThisStack.size() != 0) {
                AptValue *last = interp->mThisStack.top();
                if (!(thisValue->isCIH(false) && thisValue->c_cih(false)->mParent == last) && thisValue != last) {
                    AptNativeHash *hash = last->GetNativeHashVirtual();
                    while (hash) {
                        AptValue *proto = hash->Get__Proto__();
                        if (proto && proto == thisValue) {
                            isNew = 0;
                            break;
                        }
                        hash = proto ? proto->GetNativeHashVirtual() : 0;
                    }
                }
            }
            if (isNew == 1) {
                pushed = 1;
                if (self->isObject())
                    self->c_object()->setInMainInst(1);
                interp->mThisStack.push(self);
            }
        }
        int held = 0;
        if (thisValue->getRefCount() == 1) {
            thisValue->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1A21);
            held = 1;
        }
        if (thisValue->isMCInParentChain()) {
            if (thisValue == gpGlobalMovieclipPrototype)
                thisValue = interp->mContexts.at(1);
            if (thisValue == context->mGlobal) {
                if (function->isScriptFunction()) {
                    AptScriptFunctionBase *script = function->c_scriptfunction();
                    AptCIH *cih = script->mCIH;
                    script->mCIH = (AptCIH *)context->mScope;
                    interp->callFunction(thisValue, function, count);
                    script->mCIH = cih;
                } else {
                    interp->callFunction(thisValue, function, count);
                }
            } else {
                interp->callFunction(thisValue, function, count);
            }
        } else {
            interp->callFunction(thisValue, function, count);
        }
        if (pushed == 1) {
            AptValue *self = interp->mThisStack.top();
            if (self->isObject())
                self->c_object()->setInMainInst(0);
            interp->mThisStack.pop();
        }
        if (held)
            thisValue->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1A72);
        if (interp->mStack.Top() != gpUndefinedValue && thisValue->isArray()
            && (name.EqualNoCase("pop") || name.EqualNoCase("shift")))
            interp->mStack.Top()->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1A84);
        interp->mContexts.pop();
        object->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1A8A);
        countValue->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1A8B);
    } else {
        interp->stackPop(count + 3);
        interp->stackPushNoInc(gpUndefinedValue);
    }
}

// Flash 5's comparisons: two strings by their text, anything else as numbers.
void AptActionInterpreter::_FunctionAptActionLessThan2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined())) {
        interp->stackPop(2);
        interp->stackPush(gpUndefinedValue);
        return;
    }
    int holds;
    if (top->isString() && second->isString()) {
        holds = strcmp(second->c_string()->GetInternalString()->c_str(), top->c_string()->GetInternalString()->c_str()) < 0;
    } else {
        if (_isNaN(top) || _isNaN(second)) {
            interp->stackPop(2);
            interp->stackPush(gpUndefinedValue);
            return;
        }
        if (top->isFloat() || second->isFloat())
            holds = second->toFloat() < top->toFloat();
        else
            holds = second->toInteger() < top->toInteger();
    }
    AptValue *result = AptBoolean::Create(holds != 0);
    interp->stackPop(2);
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionGreater(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined())) {
        interp->stackPop(2);
        interp->stackPush(gpUndefinedValue);
        return;
    }
    int holds;
    if (top->isString() && second->isString()) {
        holds = strcmp(top->c_string()->GetInternalString()->c_str(), second->c_string()->GetInternalString()->c_str()) < 0;
    } else {
        if (top->isFloat() || second->isFloat())
            holds = second->toFloat() > top->toFloat();
        else
            holds = second->toInteger() > top->toInteger();
    }
    AptValue *result = AptBoolean::Create(holds != 0);
    interp->stackPopAndPush(2, result);
}

// No conversions: only values of the same type are equal, except an integer and a float. The
// strings are compared without their case.
void AptActionInterpreter::_FunctionAptActionStrictEquals(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    int equal = 0;
    if (top->getVtblIndex() == 0x13)
        top = gpUndefinedValue;
    if (second->getVtblIndex() == 0x13)
        second = gpUndefinedValue;
    if (AptGetSwfVersion() == 7) {
        if (top->isUndefined())
            equal = 1;
        if (second->isUndefined())
            equal++;
        if (equal > 0) {
            interp->stackPopAndPush(2, AptBoolean::Create(equal == 2));
            return;
        }
    }
    if (((top->isInteger() || top->isFloat()) && (second->isInteger() || second->isFloat()))
        || top->getVtblIndex() == second->getVtblIndex()) {
        switch (top->getVtblIndex()) {
        case 1:
        case 0x2A:
            if (second->c_string()->GetInternalString()->EqualNoCaseInline(*top->c_string()->GetInternalString()))
                equal = 1;
            break;
        case 6: {
            float number = top->toFloat();
            if (second->isInteger())
                equal = fabsf(number - second->toInteger()) < 0.001f;
            else
                equal = fabsf(number - second->toFloat()) < 0.001f;
            break;
        }
        case 5:
        case 7: {
            int number = top->toInteger();
            if (second->isInteger())
                equal = number == second->toInteger();
            else
                equal = fabsf(number - second->toFloat()) < 0.001f;
            break;
        }
        default:
            equal = top == second;
            break;
        }
    }
    interp->stackPopAndPush(2, AptBoolean::Create(equal != 0));
}

void AptActionInterpreter::_FunctionAptActionToNumber(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    if (!value->isFloat() && !value->isInteger()) {
        AptValue *result = gpUndefinedValue;
        if (!_isNaN(value)) {
            if (AptGetSwfVersion() == 7 && value->isUndefined()) {
                interp->stackPop();
                interp->stackPush(result);
                return;
            }
            EAStringC text;
            value->toString(text);
            int point = text.UTF8_Find(".", 0);
            if (point != -1 && point != text.Size())
                result = AptFloat::Create(value->toFloat());
            else
                result = AptInteger::Create(value->toInteger());
        }
        interp->stackPop();
        interp->stackPush(result);
    }
}

void AptActionInterpreter::_FunctionAptActionThrow(AptActionInterpreter *interp, LocalContextT *context)
{
    interp->throwValue(interp->stackAt(0));
    interp->stackPop();
}
