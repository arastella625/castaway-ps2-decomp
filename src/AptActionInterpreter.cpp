// The Apt headers come before EAStringC's inline bodies: AptString::Create and cpy call the
// out-of-line string copies, as the game's do (_FunctionAptActionToString), while the
// functions of this file inline them.
#define EASTRINGC_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptNativeFunction.h"
#include "AptScriptFunctionBase.h"
#include "AptAnimation.h"
#include "AptCIH.h"
#include "AptTextFormat.h"
// After AptCIH.h, whose in-class inlines call getVtblIndex and isUndefined out of line as the
// game does, and before AptString.h, whose c_string inlines getVtblIndex (valueToObject).
#include "_Apt.h"
#include "AptArray.h"
#include "AptString.h"
#include "AptGlobal.h"
#include "AptDate.h"
#include "AptMiscObjects.h"
#include "AptScriptColour.h"
#include "AptSound.h"
#include "AptXml.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "StringPool.h"
#include "Apt.h"
#include "common/StringFunctions.h"

// Wii: the url prefix of a command to the game, "FSCommand:".
extern const char *FSCOMMAND; // 0x49DF98

extern "C" double fmod(double x, double y); // 0x47AAA8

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

AptValue *AptActionInterpreter::_doCloneSprite(AptCIH *scope, AptValue *context, AptValue *source, AptValue *name,
                                               int depth, AptValue *initObject)
{
    AptCIH *copy = 0;
    AptValue *object = 0;
    valueToObject(scope, context, source, &object);
    EAStringC string;
    name->toString(string);
    if (object) {
        AptCIH *cih = object->c_cih(false);
        if (!cih->mParent)
            return gpUndefinedValue;
        copy = cih->mParent->getSpriteInstBase()->mDisplayList.placeObject(
            0, depth, cih->getSpriteInstBase()->mCharacter, &string, cih->mParent, 1, -1,
            &cih->mColorTransform, &cih->mMatrix,
            cih->isSpriteInstBase(false) ? cih->getSpriteInstBase()->mActions : 0,
            cih->isMorphInst() ? cih->getMorphInst()->mRatio : 0.0f, initObject);
        if (cih->getSpriteInstBase()->mOwnsCharacter == 1) {
            AptCIH *clone = 0;
            AptCIH *before = 0;
            cih->mParent->getSpriteInstBase()->mDisplayList.mState->findInst(depth, &string, &before, &clone);
            if (clone->isCIH(false))
                clone->getSpriteInstBase()->mOwnsCharacter = 1;
        }
        gpPool->_tickNewInsts();
    }
    if (copy)
        return copy;
    return gpUndefinedValue;
}

void AptActionInterpreter::valueToObject(AptValue *scope, AptValue *context, AptValue *value, AptValue **object)
{
    if (value->isCIH(false) || value->ContainsNativeHashVirtual()) {
        *object = value;
    } else if (value->isString()) {
        *object = getObject(scope, context, value->c_string()->GetInternalString());
    }
}

// Wii: these three are in _Apt.h.
AptStringObject::~AptStringObject()
{
    if (mString)
        mString->Release(__PRETTY_FUNCTION__, APT_SOURCE_DIR "_Apt.h", 0x149);
    mString = 0;
}

void AptStringObject::setString(AptString *string)
{
    string->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "_Apt.h", 0x14f);
    mString = string;
}

// A String object has its string's members first, then its own.
AptValue *AptStringObject::objectMemberLookup(AptValue *context, const AptNativeString *name) const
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

// Wii: second - top; integers stay integers. From Flash 7 on an undefined operand gives
// undefined.
void AptActionInterpreter::_FunctionAptActionSubtract(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        if (top->isInteger() && second->isInteger()) {
            int subtrahend = top->c_integer()->GetInt();
            result = AptInteger::Create(second->c_integer()->GetInt() - subtrahend);
        } else {
            float subtrahend = top->toFloat();
            result = AptFloat::Create(second->toFloat() - subtrahend);
        }
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

// Wii: the C library's fmodf, named by the Wii call in _FunctionAptActionModulo.
extern "C" float fmodf(float x, float y); // 0x35DC08

// Wii: second % top, always a float; a zero divisor gives undefined.
void AptActionInterpreter::_FunctionAptActionModulo(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *top = interp->stackAt(0);
    AptValue *second = interp->stackAt(1);
    AptValue *result = 0;
    if (AptGetSwfVersion() == 7 && (top->isUndefined() || second->isUndefined()))
        result = gpUndefinedValue;
    if (!result) {
        float divisor = top->toFloat();
        if (divisor == 0.0f)
            result = gpUndefinedValue;
        else
            result = AptFloat::Create(fmodf(second->toFloat(), divisor));
    }
    interp->stackPop(2);
    interp->stackPush(result);
}

// BUG: a value that is not a string is converted into a null string, which is then read.
void AptActionInterpreter::loadVariables(AptValue *target, AptValue *context, const EAStringC *url)
{
    AptValue *value;
    if (!url)
        value = gAptFuncs.mLoadVariablesNULL();
    else
        value = gAptFuncs.mLoadVariables(url->c_str());
    EAStringC *text = 0;
    if (value->isString())
        text = &value->c_string()->mString;
    else
        value->toString(*text);
    const char *pair = text->c_str();
    EAStringC name;
    EAStringC setting;
    while ((pair = urlDecode(pair, name, setting)) != 0) {
        if (!name.IsEmpty()) {
            AptString *string = AptString::Create();
            string->mString = setting;
            setVariable(target, context, &name, string, 1, 1, 0);
        }
    }
}

// Wii: follows a target path ("/a.b.c:name" or "a..b") from scope; puts the object holding
// the last part in *object and the part after it in name. Returns whether the path started at
// the root. The PS2 body differs from the Wii's: it sets *object as it goes.
// NON_MATCHING: 2 of 132 words differ: the game keeps path's text in a1 for the root test and
// we use a0. Tried: in++ on one variable (126), in = text first (126), *object stored before the
// if (126), the buffer pointer set before it (31 differ), name cleared first (122), the text read
// first, through a char local or c_str() twice (29 differ), in chosen by ?: after the if (119),
// and, all still 2: the root branch's statements in any order, absolute declared after the text,
// the buffer declared first, the operands of the test swapped.
#ifdef NON_MATCHING
int AptActionInterpreter::getContext(AptValue *scope, AptValue *context, const EAStringC *path,
                                     AptValue **object, char *name)
{
    int absolute = 0;
    const char *text = path->c_str();
    const char *in;
    *name = 0;
    if (*text == '/') {
        in = text + 1;
        absolute = 1;
        scope = gpPool->mDisplayList.mState->mHead->mNext;
        *object = scope;
    } else {
        *object = scope;
        in = text;
    }
    char buffer[256];
    char *out = buffer;
    for (;;) {
        switch (*in) {
        case '.':
            if (in[1] == '.') {
                *out++ = *in++;
                *out++ = *in++;
                continue;
            }
            if (in[1] == 0) {
                *object = 0;
                return absolute;
            }
            *out = 0;
            {
                EAStringC part(buffer);
                scope = scope->findChild(&part, context);
            }
            context = 0;
            if (!scope) {
                *object = 0;
                return absolute;
            }
            in++;
            out = buffer;
            continue;
        case ':': {
            *out = 0;
            AptValue *target;
            {
                EAStringC part(buffer);
                target = scope->findChild(&part, context);
            }
            context = 0;
            if (target) {
                *object = target;
                strcpy(name, in + 1);
                return absolute;
            }
            in++;
            out = buffer;
            continue;
        }
        case 0:
            *out = 0;
            if (context)
                scope = context;
            *object = scope;
            strcpy(name, buffer);
            return absolute;
        }
        *out++ = *in++;
    }
}
#endif

int AptActionInterpreter::getContext(AptValue *scope, AptValue *context, const EAStringC *path,
                                     AptValue **object, EAStringC &name)
{
    int plain = 1;
    const char *in = path->c_str();
    char c;
    while ((c = *in++) != 0) {
        if (c < '0') {
            plain = 0;
            break;
        }
        if (c == ':') {
            plain = 0;
            break;
        }
    }
    if (plain && !context) {
        name = *path;
        *object = scope;
        return 0;
    }
    char buffer[256];
    int result = getContext(scope, context, path, object, buffer);
    name = EAStringC(buffer);
    return result;
}

// Wii: var name = value: a local inside a function, else a variable of the scope.
void AptActionInterpreter::_FunctionAptActionDefineLocal(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *name = interp->stackAt(1);
    if (interp->mFunction)
        interp->mFunction->SetInLocalScope(name->c_string()->GetInternalString(), value);
    else
        interp->setVariable(context->mScope, context->mContext, name->c_string()->GetInternalString(), value, 0,
                            1, 0);
    interp->stackPop(2);
}

// Wii: var name: declared undefined unless it already exists. The reference is needed to match:
// it takes gpUndefinedValue's address at the top.
void AptActionInterpreter::_FunctionAptActionDefineLocal2(AptActionInterpreter *interp, LocalContextT *context)
{
    EAStringC *name = interp->stackAt(0)->c_string()->GetInternalString();
    AptScriptFunctionBase *function = interp->mFunction;
    AptValue *&undefined = gpUndefinedValue;
    if (function) {
        if (!function->ExistsInLocalScope(name))
            function->SetInLocalScope(name, gpUndefinedValue);
    } else if (interp->getVariable(context->mScope, context->mContext, name, 0, 1, 0)->isUndefined()) {
        interp->setVariable(context->mScope, context->mContext, name, undefined, 0, 1, 0);
    }
    interp->stackPop();
}

// Wii: substring(text, start, count), start counted from 1 in UTF-8 characters; a negative
// count takes the rest.
void AptActionInterpreter::_FunctionAptActionSubString(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *countValue = interp->stackAt(0);
    AptValue *startValue = interp->stackAt(1);
    AptValue *textValue = interp->stackAt(2);
    int count = countValue->toInteger();
    int start = startValue->toInteger() - 1;
    if (start < 0)
        start = 0;
    EAStringC text;
    textValue->toString(text);
    AptString *result = AptString::Create();
    if (count == 0)
        result->mString.Clear();
    else if (count < 0)
        result->mString = text.UTF8_Mid(start);
    else
        result->mString = text.UTF8_Mid(start, count);
    interp->stackPop(3);
    interp->stackPush(result);
}

// Wii: trace(value): "AptTrace: " and the value's text, to the game's trace callback.
void AptActionInterpreter::_FunctionAptActionTrace(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    EAStringC text;
    AptString *undefinedText = 0;
    if (AptGetSwfVersion() == 7 && value->isUndefined()) {
        undefinedText = AptString::Create();
        undefinedText->cpy(StringPool::GetString(0xa9)->c_str());
        undefinedText->toString(text);
    }
    if (!undefinedText)
        value->toString(text);
    EAStringC line("AptTrace: ");
    line += text;
    line += "\n";
    gAptFuncs.mTrace("%s", line.c_str());
    interp->stackPop();
}

// Wii: an Object (StringPool code 0x64) from count name/value pairs, each value above its
// name on the stack.
void AptActionInterpreter::_FunctionAptActionInitObject(AptActionInterpreter *interp, LocalContextT *context)
{
    int count = interp->stackAt(0)->toInteger();
    interp->stackPop();
    AptValue *object =
        interp->_createObject(context->mScope, context->mContext, StringPool::GetString(0x64), 0, true);
    if (object) {
        for (int i = 0, slot = 0; i < count; i++, slot += 2) {
            AptValue *value = interp->stackAt(slot);
            AptValue *nameValue = interp->stackAt(slot + 1);
            EAStringC name;
            nameValue->toString(name);
            ((AptObject *)object)->Set(&name, value);
        }
        interp->stackPop(count * 2);
        interp->stackPush(object);
        object->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1543);
    } else {
        interp->stackSafePop(count * 2);
        interp->stackPush(gpUndefinedValue);
    }
}

// Wii: object[member]: an array's element by number, an extern's member from the game, or
// a member by name.
void AptActionInterpreter::_FunctionAptActionGetMember(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *member = interp->stackAt(0);
    AptValue *object = interp->stackAt(1);
    if (object->isUndefined() || member->isUndefined()) {
        interp->stackPop(2);
        interp->stackPush(gpUndefinedValue);
    } else if (object->isArray() && (member->isInteger() || member->isFloat())) {
        interp->stackPopAndPush(2, object->c_array()->get(member->toInteger()));
    } else if (object->isExtern()) {
        interp->stackPopAndPush(2, gAptFuncs.mGetExternMember(member->c_string()->GetInternalString()->c_str()));
    } else {
        EAStringC name;
        member->toString(name);
        interp->stackPopAndPush(2, interp->getVariable(object, 0, &name, 1, 0, 1));
    }
}

// Wii: name(arguments): the function by name (a path finds its object), or the first
// element of an array.
void AptActionInterpreter::_FunctionAptActionCallFunction(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *countValue = interp->stackAt(1);
    EAStringC name;
    int count = countValue->toInteger();
    AptValue *object = 0;
    if (value->isArray())
        value = value->c_array()->get(0);
    AptValue *function;
    if (value->isString()) {
        getContext(context->mScope, context->mContext, value->c_string()->GetInternalString(), &object, name);
        function = interp->getVariable(object, context->mContext, &name, 1, 1, 0);
    } else
        function = value;
    function->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x13fc);
    interp->stackPop(2);
    interp->callFunction(object ? object : context->mScope, function, count);
    function->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1418);
}

// Wii: object[member] = value: an array's element by number, a member by name (setting the
// member named by StringPool code 0 marks an object as having a class), or an extern's member
// through the game.
void AptActionInterpreter::_FunctionAptActionSetMember(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *value = interp->stackAt(0);
    AptValue *member = interp->stackAt(1);
    AptValue *object = interp->stackAt(2);
    if (object->isArray() && (member->isInteger() || member->isFloat())) {
        object->c_array()->set(member->toInteger(), value);
    } else if (object->ContainsNativeHashVirtual() || object->isCIH(false)) {
        EAStringC name;
        member->toString(name);
        interp->setVariable(object, context->mContext, &name, value, 1, 0, 1);
        if (name.EqualsInline(*StringPool::GetString(0)) && (object->isObject() || object->isCIH(false)))
            object->setHasClass(1);
    } else if (object->isExtern()) {
        EAStringC text;
        value->toString(text);
        gAptFuncs.mSetExternMember(member->c_string()->GetInternalString()->c_str(), text.c_str());
    }
    interp->stackPop(3);
    if (gpValuesToRelease->GetNumValues() && !interp->mStack.GetSize())
        gpValuesToRelease->ReleaseValues();
}

// Wii: startDrag: the target (a clip or its path), whether to lock its centre to the mouse, and
// whether it stays within a rectangle, whose four corners then follow on the stack.
void AptActionInterpreter::_FunctionAptActionStartDragMovie(AptActionInterpreter *interp, LocalContextT *context)
{
    AptValue *target = interp->stackAt(0);
    if (target->isString()) {
        AptValue *object = 0;
        EAStringC name;
        getContext(context->mScope, context->mContext, target->c_string()->GetInternalString(), &object, name);
        target = interp->getVariable(object, context->mContext, &name, 1, 1, 0);
    }
    target->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x121e);
    int count = 3;
    gpPool->mDragged = target;
    gpPool->mDragOffsetX = 0.0f;
    gpPool->mDragOffsetY = 0.0f;
    gpPool->mDragLimits.x1 = -9999.0f;
    gpPool->mDragLimits.y1 = -9999.0f;
    gpPool->mDragLimits.x2 = -9999.0f;
    gpPool->mDragLimits.y2 = -9999.0f;
    if (!interp->stackAt(1)->isInteger()) {
        gpPool->mDragOffsetX = gpPool->mMouseX - target->c_cih(false)->mMatrix.tx;
        gpPool->mDragOffsetY = gpPool->mMouseY - target->c_cih(false)->mMatrix.ty;
    }
    if (interp->stackAt(2)->isInteger()) {
        count = 7;
        gpPool->mDragLimits.y2 = interp->stackAt(3)->toFloat();
        gpPool->mDragLimits.x2 = interp->stackAt(4)->toFloat();
        gpPool->mDragLimits.y1 = interp->stackAt(5)->toFloat();
        gpPool->mDragLimits.x1 = interp->stackAt(6)->toFloat();
    }
    interp->stackPop(count);
}

void AptActionInterpreter::unresolveStream(unsigned char *stream, unsigned char *data, int *count)
{
    _parseStream(stream, data, 0, count);
}

void AptActionInterpreter::resolveStream(unsigned char *stream, unsigned char *data, AptConstFile *constants, int *count)
{
    _parseStream(stream, data, constants, count);
}

void AptActionInterpreter::initialize(const AptInitParmsT &parms)
{
    mStack.Init(parms.mStackSize);
    mThisStack.init(parms.mObjectStackSize);
    mStack18.init(parms.mObjectStackSize);
    mContexts.init(parms.mObjectStackSize);
    mShuttingDown = 0;
    mStackFloor = 0;
    AptScriptFunctionBase::InitializeStaticData(parms);
}

void AptActionInterpreter::shutdown()
{
    mStack.Shutdown();
    mThisStack.shutdown();
    mStack18.shutdown();
    mContexts.shutdown();
    AptScriptFunctionBase::ShutdownStaticData();
}

// The object a path names, if it can hold members; no path is the scope itself.
AptValue *AptActionInterpreter::getObject(AptValue *scope, AptValue *context, const EAStringC *path)
{
    EAStringC name;
    if (path->Size() == 0)
        return scope;
    AptValue *object;
    getContext(scope, context, path, &object, name);
    if (object) {
        AptValue *child = object->findChild(&name, context);
        if (child && child->ContainsNativeHashVirtual())
            return child;
    }
    return 0;
}

// Writes the clip's path from its level. A clip without a name is given one, instance and its
// depth, which its parent then knows it by.
void _getNameString(AptCIH *cih, EAStringC &name, NameStringType type)
{
    const char *separator = type == NameStringType_Slash ? "/" : ".";
    AptCIH *parent = cih->mParent;
    if (!parent) {
        if ((type == NameStringType_Slash && cih->mDepth != 0) || type == NameStringType_Dot) {
            char text[16];
            sprintf(text, "_level%d", cih->mDepth);
            name = EAStringC(text);
        }
    } else {
        _getNameString(parent, name, type);
        if (!cih->mName.IsEmpty()) {
            name += separator + cih->mName;
        } else {
            int depth = cih->mDepth;
            EAStringC instance;
            name += separator;
            instance.Format("instance%ld", depth);
            name += instance;
            cih->mName = instance;
            parent->getCharacterInst()->mNativeHash->Set(&instance, cih);
        }
    }
}

AptValue *AptActionInterpreter::getVariable(AptValue *scope, AptValue *context, const EAStringC *name, int unused,
                                            int useScopeChain, int isMember)
{
    EAStringC part;
    if (name->c_str()[0] == '$') {
        AptString *string = AptString::Create();
        string->cpy(name);
        return string;
    }
    AptValue *object;
    int absolute = 0;
    if (!isMember) {
        absolute = getContext(scope, context, name, &object, part);
    } else {
        object = scope;
        part = *name;
    }
    if (part.IsEmpty()) {
        if (object)
            return object;
        return gpUndefinedValue;
    }
    if (absolute == 1 && object) {
        AptValue *value = object->findChild(&part, context);
        if (value)
            return value;
    }
    if (useScopeChain && mFunction) {
        AptValue *value = mFunction->GetInScopeChain(&part);
        if (value)
            return value;
    }
    if (!object || object->isUndefined()) {
        if (context)
            return getVariable(scope, 0, name, unused, 1, 0);
        return gpUndefinedValue;
    }
    AptValue *value = object->objectMemberLookup(object, &part);
    if (value)
        return value;
    value = object->findChild(&part, context);
    if (value)
        return value;
    if (context)
        return getVariable(scope, 0, name, unused, 1, 0);
    if (!object->isCIH(false) && mFunction && !isMember) {
        AptNativeHash *hash = mFunction->mParentAnim->GetNativeHashVirtual();
        if (hash) {
            value = hash->Lookup(&part);
            if (value)
                return value;
        }
    }
    if (gAptFuncs.mVariableNotFound)
        gAptFuncs.mVariableNotFound(name->c_str());
    return gpUndefinedValue;
}

int AptActionInterpreter::setVariable(AptValue *scope, AptValue *context, const EAStringC *name, AptValue *value,
                                      int useScopeChain, int useParentScopes, int isMember)
{
    EAStringC part;
    AptValue *object;
    if (!isMember) {
        getContext(scope, context, name, &object, part);
    } else {
        object = scope;
        part = *name;
    }
    if (!object)
        return 0;
    if (object->isCIH(false) && object->c_cih(false)->isShapeInst())
        return 0;
    if (!object->isUndefined() && object->objectMemberSet(object, &part, value))
        return 1;
    if (useScopeChain) {
        if (useParentScopes && mFunction && mFunction->SetWhereExistsInScopeChain(&part, value))
            return 1;
        AptNativeHash *hash = object->GetNativeHashVirtual();
        if (hash) {
            hash->Set(&part, value);
            hash->UpdateObjectMethods(object, &part, (!value || value->isUndefined()) ? 1 : 0);
            if (object == gpGlobalObjectPrototype && value->isScriptFunction())
                value->GetNativeHashVirtual()->GetPrototype()->GetNativeHashVirtual()->Set__Proto__(0);
        } else if (!object->isCIH(false) && mFunction && !isMember) {
            AptNativeHash *parentHash = mFunction->mParentAnim->GetNativeHashVirtual();
            if (parentHash)
                parentHash->Set(&part, value);
        } else if (object->isCIH(false) && object->c_cih(false)->isButtonInst(false)) {
            AptNativeHash *parentHash = object->c_cih(false)->mParent->getNativeHash();
            if (parentHash)
                parentHash->Set(&part, value);
        }
    } else if (mFunction) {
        mFunction->SetInLocalScope(&part, value);
    } else {
        AptNativeHash *hash = object->GetNativeHashVirtual();
        if (hash) {
            hash->Set(&part, value);
            hash->UpdateObjectMethods(object, &part, (!value || value->isUndefined()) ? 1 : 0);
        }
    }
    return 1;
}

void AptActionInterpreter::callFunction(AptValue *thisValue, AptValue *function, int count)
{
    int size = mStack.GetSize() - count;
    if (function && function->isNativeFunction()) {
        AptConstantPool constants = mConstants;
        AptValue *result = ((AptNativeFunction *)function)->mMethod(thisValue, count);
        stackPopAndPush(count, result);
        mConstants = constants;
    } else if (function && function->isScriptFunction()) {
        AptConstantPool constants = mConstants;
        AptScriptFunctionBase *caller = mFunction;
        mFunction = function->c_scriptfunction();
        mConstants = mFunction->GetConstantPool();
        if (mFunction->mCIH->isUndefined()
            || (mFunction->mCIH->isLevelInst() && mFunction->mCIH->getZombieState() == 0)
            || (mFunction->mCIH->isLevelInst() && mFunction->mCIH->getZombieState() == 2)) {
            stackPop(count);
            stackPushNoInc(gpUndefinedValue);
            mFunction->mCIH = (AptCIH *)gpUndefinedValue;
        } else {
            mContexts.push(thisValue);
            mFunction->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x859);
            AptScriptFunctionState state;
            mFunction->SetupBeforeExecution(&state, thisValue);
            int numArguments = mFunction->GetNumArguments();
            int given = numArguments < count ? numArguments : count;
            int i;
            for (i = 0; i < given; i++)
                mFunction->SetArgument(stackAt(i), i);
            for (; i < numArguments; i++)
                mFunction->SetArgument(gpUndefinedValue, i);
            stackPop(count);
            AptCIH *root = mFunction->mParentAnim->getRootAnimation();
            AptCharacterInst *animation = root ? root->getAnimationInst() : 0;
            runStream(mFunction->GetByteCodeBase(), mFunction->mCIH, mFunction->GetByteCodeSize(), animation);
            mFunction->CleanupAfterExecution(&state);
            mFunction->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x87b);
            mContexts.pop();
        }
        mFunction = caller;
        mConstants = constants;
    } else {
        stackPop(count);
        stackPushNoInc(gpUndefinedValue);
    }
    int newSize = mStack.GetSize();
    if (doUnwindStack() && newSize > size)
        stackPop(newSize - size);
}

// The names of an object's members and of its prototypes', pushed for a for..in loop with the
// undefined value below them. __proto__ (string 0) and constructor (0x78) are left out.
void AptActionInterpreter::_doEnumerate(AptValue *scope, AptValue *context)
{
    AptValue *object = stackAt(0);
    if (object->isString())
        object = getVariable(scope, context, object->c_string()->GetInternalString(), 1, 1, 0);
    stackPopNoDec();
    stackPushNoInc(gpUndefinedValue);
    AptNativeHash *hash = object->GetNativeHashVirtual();
    while (hash) {
        for (AptHashItem *item = hash->GetFirstItem(); item; item = hash->GetNextItem(item)) {
            if (!item->mKey.EqualNoCaseInline(*StringPool::GetString(0)) &&
                !item->mKey.EqualNoCaseInline(*StringPool::GetString(0x78))) {
                AptString *string = AptString::Create();
                string->cpy(&item->mKey);
                stackPush(string);
            }
        }
        AptValue *proto = hash->Get__Proto__();
        hash = proto ? proto->GetNativeHashVirtual() : 0;
    }
    object->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0xa6b);
}

AptRegister::~AptRegister()
{
}

AptLookup::~AptLookup()
{
}

// Makes an object of the class a script names, gives it the prototype of the constructor, and
// runs the constructor with count arguments from the stack. Returns 0, dropping the arguments,
// if the name is not a constructor's.
// Its place in this file matters: the compiler picks the registers of two string addresses by a
// hash of their labels, whose numbers count up through the file.
AptObject *AptActionInterpreter::_createObject(AptValue *scope, AptValue *context, const AptNativeString *name,
                                               int count, bool construct)
{
    AptObject *object = 0;
    AptValue *constructor = getVariable(scope, context, name, 1, 1, 0);
    if (!constructor->isUndefined() && constructor->CanCreateScriptObject()) {
        if (name->EqualNoCase("Sound")) {
            object = new AptSound(scope->c_cih(false));
        } else if (name->EqualNoCase("Array")) {
            AptArray *array = new AptArray;
            if (count == 1 && ((stackAt(0)->isInteger() && stackAt(0)->toInteger() >= 0) ||
                               (stackAt(0)->isFloat() && fmod(stackAt(0)->toFloat(), 1.0) == 0.0f))) {
                array->set(stackAt(0)->toInteger() - 1, gpUndefinedValue);
            } else {
                for (int i = 0; i < count; i++)
                    array->set(i, stackAt(i));
            }
            object = array;
        } else if (name->EqualNoCase("String")) {
            EAStringC text;
            AptString *string = AptString::Create();
            if (count == 1)
                stackAt(0)->toString(text);
            string->mString = text;
            constructor = gpGlobalGlobalObject->Lookup(StringPool::GetString(0x9D));
            object = new AptStringObject(string);
        } else if (name->EqualNoCase("Date")) {
            object = new AptDate(count > 0 ? stackAt(0)->toInteger() : -1, count > 1 ? stackAt(1)->toInteger() : -1,
                                 count > 2 ? stackAt(2)->toInteger() : -1, count > 3 ? stackAt(3)->toInteger() : -1,
                                 count > 4 ? stackAt(4)->toInteger() : -1, count > 5 ? stackAt(5)->toInteger() : -1,
                                 count > 6 ? stackAt(6)->toInteger() : -1);
        } else if (name->EqualNoCase("TextFormat")) {
            object = new AptTextFormat(
                count > 0 ? stackAt(0) : gpUndefinedValue, count > 1 ? stackAt(1)->toFloat() : -1.0f,
                count > 2 ? stackAt(2)->toInteger() : -1, count > 3 ? stackAt(3)->toInteger() : -1,
                count > 4 ? stackAt(4)->toInteger() : -1, count > 5 ? stackAt(5)->toInteger() : -1,
                count > 6 ? stackAt(6)->toInteger() : 0, count > 7 ? stackAt(7)->toInteger() : 0,
                count > 8 ? stackAt(8) : gpUndefinedValue, count > 9 ? stackAt(9)->toInteger() : -1,
                count > 10 ? stackAt(10)->toInteger() : -1, count > 11 ? stackAt(11)->toInteger() : -1,
                count > 12 ? stackAt(12)->toInteger() : -1);
        } else if (name->EqualNoCase("Color")) {
            AptValue *clip = stackAt(0);
            if (clip->isString()) {
                clip = getObject(scope, 0, clip->c_string()->GetInternalString());
                object = new AptScriptColour(clip);
            } else {
                object = new AptScriptColour(clip);
            }
        } else if (name->EqualNoCase("MovieClip")) {
            object = new AptMovieClip;
        } else if (name->EqualNoCase("XML")) {
            if (count == 1)
                object = new AptXml(stackAt(0));
            else
                object = new AptXml(0);
        } else if (name->EqualNoCase("LoadVars")) {
            object = new AptLoadVars;
        } else if (name->EqualNoCase("Error")) {
            if (count == 1) {
                EAStringC message;
                stackAt(0)->toString(message);
                object = new AptError(message);
            } else {
                object = new AptError;
            }
        } else {
            object = new AptObject((AptVirtualFunctionTable_Indices)0x1b, 8);
        }
        object->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x9F9);
        AptNativeHash *hash = constructor->GetNativeHashVirtual();
        AptValue *prototype = hash->GetPrototype();
        if (!prototype) {
            AptPrototype *made = new AptPrototype;
            made->SetSuperConstructor(constructor);
            prototype = made;
            hash->SetPrototype(prototype);
        }
        object->setHasClass(1);
        object->setInMainInst(1);
        object->mHash.Set__Proto__(prototype);
        if (constructor->isObject() || constructor->isScriptFunction()) {
            int interfaceCount;
            AptArray *interfaces = ((AptObject *)constructor)->GetImplementedObjects(&interfaceCount);
            if (interfaceCount > 0)
                object->SetImplementedObjects(interfaces, interfaceCount);
        }
        if (construct) {
            mContexts.push(object);
            callFunction(object, constructor, count);
            mStack.Pop();
            mContexts.pop();
        }
        object->setInMainInst(0);
    } else {
        stackSafePop(count);
    }
    return object;
}

