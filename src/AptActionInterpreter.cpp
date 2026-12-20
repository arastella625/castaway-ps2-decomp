// The Apt headers come before EAStringC's inline bodies: AptString::Create and cpy call the
// out-of-line string copies, as the game's do (_FunctionAptActionToString), while the
// functions of this file inline them.
#define EASTRINGC_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptScriptFunctionBase.h"
#include "AptCIH.h"
// After AptCIH.h, whose in-class inlines call getVtblIndex and isUndefined out of line as the
// game does, and before AptString.h, whose c_string inlines getVtblIndex (valueToObject).
#include "_Apt.h"
#include "AptArray.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "StringPool.h"
#include "Apt.h"
#include "common/StringFunctions.h"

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

void AptActionInterpreter::valueToObject(AptValue *scope, AptValue *context, AptValue *value, AptValue **object)
{
    if (value->isCIH(false) || value->ContainsNativeHashVirtual()) {
        *object = value;
    } else if (value->isString()) {
        *object = getObject(scope, context, value->c_string()->GetInternalString());
    }
}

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

extern "C" const char _ctype_[];
extern "C" unsigned long strtoul(const char *s, char **end, int base); // 0x47DE58

// Wii: the character a %XY escape stands for; a pair that is not hex stays the second
// character. Wii calls isxdigit; PS2 inlines its table test (0x44 is hex digit or digit).
char _escape2Char(char high, char low)
{
    char result;
    if ((_ctype_ + 1)[(int)high] & 0x44) {
        char digits[3];
        digits[0] = high;
        digits[1] = low;
        digits[2] = 0;
        result = (unsigned char)strtoul(digits, 0, 16);
    } else {
        result = low;
    }
    return result;
}

void AptActionInterpreter::_FunctionAptActionCloneSprite(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *depth = interp->stackAt(0);
    AptValue *name = interp->stackAt(1);
    AptValue *source = interp->stackAt(2);
    interp->_doCloneSprite((AptCIH *)context->mScope, context->mContext, source, name, depth->toInteger(), 0);
    interp->stackPop(3);
}

// Wii: an undefined value stays undefined from Flash 7 on; before that it becomes 0.
void AptActionInterpreter::_FunctionAptActionToInteger(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && value->isUndefined())
        result = gpUndefinedValue;
    if (!result)
        result = AptInteger::Create(value->toInteger());
    interp->stackPop();
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionGetVariable(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    if (!nameValue->isUndefined()) {
        EAStringC name;
        nameValue->toString(name);
        AptValue *value = interp->getVariable(context->mScope, context->mContext, &name, 1, 1, 0);
        interp->stackPop();
        interp->stackPush(value);
    }
}

void AptActionInterpreter::_FunctionAptActionSetVariable(AptActionInterpreter *interp, LocalContextT *context)
{
    EAStringC name;
    AptValue *value = interp->stackAt(0);
    interp->stackAt(1)->toString(name);
    interp->setVariable(context->mScope, context->mContext, &name, value, 1, 1, 0);
    interp->stackPop(2);
    if (gpValuesToRelease->GetNumValues() && interp->mStack.GetSize() == 0)
        gpValuesToRelease->ReleaseValues();
}

// Wii: delete of a name in the current scope: setVariable with no value; always pushes 1.
void AptActionInterpreter::_FunctionAptActionDelete2(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    EAStringC name;
    nameValue->toString(name);
    interp->setVariable(context->mScope, context->mContext, &name, 0, 1, 1, 0);
    interp->stackPop();
    interp->stackPush(AptInteger::Create(1));
}

void AptActionInterpreter::_FunctionAptActionIncrement(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && value->isUndefined())
        result = gpUndefinedValue;
    if (!result) {
        if (value->isInteger())
            result = AptInteger::Create(value->toInteger() + 1);
        else
            result = AptFloat::Create(value->toFloat() + 1.0f);
    }
    interp->stackPop();
    interp->stackPush(result);
}

void AptActionInterpreter::_FunctionAptActionDecrement(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && value->isUndefined())
        result = gpUndefinedValue;
    if (!result) {
        if (value->isInteger())
            result = AptInteger::Create(value->toInteger() - 1);
        else
            result = AptFloat::Create(value->toFloat() - 1.0f);
    }
    interp->stackPop();
    interp->stackPush(result);
}

// Wii: the clip property numbered index of target; undefined when there is no such clip.
void AptActionInterpreter::_FunctionAptActionGetProperty(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *index = interp->stackAt(0);
    AptValue *object;
    valueToObject(context->mScope, context->mContext, interp->stackAt(1), &object);
    if (object) {
        int property = index->toInteger();
        AptValue *value = interp->getVariable(object, context->mContext,
                                              StringPool::GetString(gaszPropertyNames[property]), 1, 1, 0);
        interp->stackPop(2);
        interp->stackPush(value);
    } else {
        interp->stackPop(2);
        interp->stackPush(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionSetProperty(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *index = interp->stackAt(1);
    AptValue *object;
    valueToObject(context->mScope, context->mContext, interp->stackAt(2), &object);
    int property = index->toInteger();
    if (object)
        interp->setVariable(object, context->mContext, StringPool::GetString(gaszPropertyNames[property]), value, 1,
                            1, 0);
    interp->stackPop(3);
}

// Wii: delete of a member of an object: only an object with members is touched; always
// pushes 1.
void AptActionInterpreter::_FunctionAptActionDelete(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    AptValue *object = interp->stackAt(1);
    if (object->ContainsNativeHashVirtual()) {
        EAStringC name;
        nameValue->toString(name);
        interp->setVariable(object, context->mContext, &name, 0, 1, 1, 0);
    }
    interp->stackPop(2);
    interp->stackPush(AptInteger::Create(1));
}

// Wii: a string stays; from Flash 7 on undefined becomes "undefined" (StringPool code 0xA9).
void AptActionInterpreter::_FunctionAptActionToString(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    if (!value->isString()) {
        if (AptGetSwfVersion() == 7 && value->isUndefined()) {
            AptString *string = AptString::Create();
            string->cpy(StringPool::GetString(0xa9)->c_str());
            interp->stackPop();
            interp->stackPush(string);
        } else {
            EAStringC text;
            value->toString(text);
            interp->stackPop();
            AptString *string = AptString::Create();
            string->mString = text;
            interp->stackPush(string);
        }
    }
}

// Wii: from Flash 7 on an undefined operand reads "undefined".
void AptActionInterpreter::_FunctionAptActionStringAdd(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *second = interp->stackAt(0);
    AptValue *first = interp->stackAt(1);
    if (AptGetSwfVersion() == 7) {
        AptString *undefinedText = AptString::Create();
        undefinedText->cpy(StringPool::GetString(0xa9)->c_str());
        if (second->isUndefined())
            second = undefinedText;
        if (first->isUndefined())
            first = undefinedText;
    }
    AptValue *result = _concatAsStrings(second, first);
    interp->stackPop(2);
    interp->stackPush(result);
}

AptValue *AptActionInterpreter::cbCallMethod_unescape(AptValue *object, int argCount)
{
    AptString *result = AptString::Create();
    AptValue *argument = gAptActionInterpreter.stackAt(0);
    if (argument->isString()) {
        EAStringC text;
        argument->toString(text);
        _unEscape(text);
        result->mString = text;
    }
    return result;
}

AptValue *AptActionInterpreter::cbCallMethod_escape(AptValue *object, int argCount)
{
    AptString *result = AptString::Create();
    if (argCount == 0)
        return result;
    AptValue *argument = gAptActionInterpreter.stackAt(0);
    if (argument->isString()) {
        EAStringC text;
        argument->toString(text);
        _escape(text);
        result->mString += text;
    }
    return result;
}

AptValue *_concatAsStrings(AptValue *second, AptValue *first)
{
    AptString *result = AptString::Create();
    if (first->isString())
        result->mString = first->c_string()->mString;
    else
        first->toString(result->mString);
    if (second->isString()) {
        result->mString += second->c_string()->mString;
    } else {
        EAStringC text;
        second->toString(text);
        result->mString += text;
    }
    return result;
}

// Wii: '+' reads as a space and %XY as the character it codes; the text is rebuilt one
// character at a time.
void _unEscape(EAStringC &text)
{
    char out[2] = "*";
    EAStringC result;
    result.Reserve(text.Size());
    const char *in = text.c_str();
    unsigned char c;
    while ((c = *in++) != 0) {
        if (c == '+') {
            out[0] = ' ';
        } else if (c == '%' && in[0]) {
            out[0] = _escape2Char(in[0], in[1]);
            in += 2;
        } else {
            out[0] = c;
        }
        result += out;
    }
    text = result;
}

// Wii: isascii(int), a C++ inline there; PS2 tests the byte's sign.
inline int isascii(int c)
{
    return (signed char)c >= 0;
}

// Wii: letters and digits stay; every other character becomes %X.
void _escape(EAStringC &text)
{
    char hex[6] = "";
    char one[2] = "";
    EAStringC result;
    result.Reserve(text.Size() * 3);
    const char *in = text.c_str();
    one[1] = 0;
    unsigned char c;
    while ((c = *in++) != 0) {
        if (!isascii(c) || !((_ctype_ + 1)[c] & 7)) {
            sprintf(hex, "%%%X", c);
            result += hex;
        } else {
            one[0] = c;
            result += one;
        }
    }
    text = result;
}

const char *AptActionInterpreter::urlDecode(const char *text, EAStringC &name, EAStringC &value)
{
    const char *equals = 0;
    const char *end = text;
    name.Clear();
    value.Clear();
    while (end && *end && *end != '&') {
        if (*end == '=')
            equals = end;
        end++;
    }
    if (equals) {
        name.Append(text, equals - text);
        _unEscape(name);
        equals++;
        value.Append(equals, end - equals);
        _unEscape(value);
        if (*end == '&')
            end++;
    } else {
        end = 0;
    }
    return end;
}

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
        context->field_0xC = 0;
        context->mContext = target;
        target->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x10ed);
    }
    interp->stackPop();
}

// Wii: a new array of the count values under the count, the top one first.
void AptActionInterpreter::_FunctionAptActionInitArray(AptActionInterpreter *interp, LocalContextT *context)
{
    int count = interp->stackAt(0)->toInteger();
    interp->stackPop();
    AptArray *array = new AptArray;
    array->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x14fc);
    for (int i = 0; i < count; i++)
        array->set(i, interp->stackAt(i));
    interp->stackSafePop(count);
    interp->stackPushNoInc(array);
}

// Wii: the new object, or undefined when no constructor made one. The stack keeps its own
// reference; _createObject's is dropped.
void AptActionInterpreter::_FunctionAptActionNewObject(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *nameValue = interp->stackAt(0);
    AptValue *countValue = interp->stackAt(1);
    EAStringC name;
    nameValue->toString(name);
    int count = countValue->toInteger();
    interp->stackPop(2);
    AptValue *object = interp->_createObject(context->mScope, context->mContext, &name, count, true);
    if (object) {
        interp->stackPush(object);
        object->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x14a7);
    } else {
        interp->stackPush(gpUndefinedValue);
    }
}

// Wii: the clip's path name; an object that is not a clip gives "", a missing one undefined.
void AptActionInterpreter::_FunctionAptActionTargetPath(AptActionInterpreter *interp, LocalContextT *context)
{
    EAStringC path;
    AptValue *object;
    valueToObject(context->mScope, context->mContext, interp->stackAt(0), &object);
    if (object) {
        if (object->isCIH(false))
            getName(object->c_cih(false), path);
        else
            path = EAStringC("");
        AptString *string = AptString::Create();
        string->mString = path;
        interp->stackPop();
        interp->stackPush(string);
    } else {
        interp->stackPop();
        interp->stackPush(gpUndefinedValue);
    }
}
