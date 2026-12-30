#include "AptGlobal.h"
#include "_Apt.h"

// The names the game itself registers come before the script's own.
AptValue *AptGlobal::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    AptValue *value = gpGlobalExtensionObject->Lookup(name);
    if (value && !value->isUndefined())
        return value;
    return gpGlobalGlobalObject->Lookup(name);
}

// A registered name can't be changed by a script; the assignment is dropped.
int AptGlobal::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    if (gpGlobalExtensionObject->Lookup(name))
        return 1;
    Set(name, value);
    return 1;
}

AptGlobal::~AptGlobal()
{
}

AptGlobalExtensionObject::~AptGlobalExtensionObject()
{
}
