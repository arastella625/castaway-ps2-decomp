#include "AptActionInterpreter.h"
#include "AptScriptFunctionBase.h"
#include "AptString.h"
#include "_Apt.h"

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
// 17 of 60 words differ (aligned; the verifier counts 36): the game reads the "defined" bit
// of the flag word as a value (sra 4, andi 1) in both inlined tests and feeds isString's
// result through a movn; ours tests it by sign (sll 27, slti). Tried: isCIH and isString as
// the Wii writes them, with the bit as (bool), as !!, or-ed in with |, and taken into a bool
// local first. In a scratch file the value form comes from (bool)field or field != 0 used
// as a value, so the inlines are likely spelled another way. The logic is the Wii's.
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