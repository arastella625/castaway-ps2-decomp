#include "AptValue.h"
#include "AptValueNoGC.h"
#include "AptGlobal.h"
#include "StringPool.h"
#include "_Apt.h"

// Is this movie clip on the prototype chain of MovieClip (string 0x5E) before it reaches
// Object's prototype (string 0x64)? Copied from the Wii, which names both through StringPool.
// NON_MATCHING: 5 of 61 words (dr.ps1). Our compiler merges the two `return 1` blocks, so the
// first test branches into the loop's copy; the game keeps the first inline and threads the
// loop's into a delay slot. Tried: while (hash) (rotates the loop), for (;;), goto, a result
// variable, bool returns, the compare's operands swapped, an else around the hash lookup.
#ifdef NON_MATCHING
int AptValue::isMCInParentChain() const
{
    AptValue *movieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(0x5e))->GetNativeHashVirtual()->GetPrototype();
    AptValue *object = gpGlobalGlobalObject->Lookup(StringPool::GetString(0x64))->GetNativeHashVirtual()->GetPrototype();
    if (this == movieClip)
        return 1;
    AptNativeHash *hash = ((AptValue *)this)->GetNativeHashVirtual();
    // for (;;) with the tests inside keeps the game's unrotated loop; while (hash) moves the
    // test to the bottom.
    for (;;) {
        if (!hash)
            return 0;
        AptValue *proto = hash->Get__Proto__();
        if (!proto)
            return 0;
        if (proto == movieClip)
            return 1;
        if (proto == object)
            return 0;
        hash = proto->GetNativeHashVirtual();
    }
}
#endif

// The value types a script may construct with new. The cases are AptVirtualFunctionTable
// indices; the Wii's jump table holds the same set.
int AptValue::CanCreateScriptObject() const
{
    switch (getVtblIndex()) {
    case 1:
    case 9:
    case 21:
    case 22:
    case 26:
    case 27:
    case 29:
    case 30:
    case 33:
    case 35:
    case 36:
    case 41:
    case 42:
    case 43:
    case 44:
        return 1;
    }
    return 0;
}

void AptValue::AddRef(const char *function, const char *file, int line)
{
    if (getVtblIndex() == gVftTrackThisType || this == gpTrackThisObject) {
        EAStringC text;
        toString(text);
    }
    setRefCount(getRefCount() + 1);
}

void AptValue::Release(const char *function, const char *file, int line)
{
    unsigned int count = getRefCount();
    if (getVtblIndex() == gVftTrackThisType || this == gpTrackThisObject) {
        EAStringC text;
        toString(text);
    }
    setRefCount(--count);
    if (count != 0)
        return;
    if (sbSuspendRefcountDeletions && IsGarbageCollected())
        return;
    if (GetMaxRefCountHit()) {
        setRefCount(0xfff);
        return;
    }
    if (GetAllowDelayedDeletion()) {
        if (IsReleaseAtEnd())
            return;
        if (!gpValuesToRelease->IsVectorFull()) {
            SetReleaseAtEnd();
            gpValuesToRelease->PushValue(this);
        } else {
            ForceDelete();
        }
    } else {
        ForceDelete();
    }
}

void AptValue::ForceDelete()
{
    PreDestroy();
    DestroyGCPointers();
    delete this;
}

AptNativeHash *AptValue::GetNativeHashVirtual()
{
    return 0;
}

int AptValue::ContainsNativeHashVirtual() const
{
    return 0;
}

int AptValue::getHasClass() const
{
    return 0;
}

void AptValue::setHasClass(int a)
{
}

AptValue *AptValue::objectMemberLookup(AptValue *a, const EAStringC *b) const
{
    return 0;
}

int AptValue::objectMemberSet(AptValue *a, const EAStringC *b, AptValue *c)
{
    return 0;
}

void AptValue::DeleteThis()
{
    delete this;
}

void AptValue::PreDestroy()
{
}

void AptValue::DestroyGCPointers()
{
}

void AptNone::AddRef(const char *function, const char *file, int line)
{
}

void AptNone::Release(const char *function, const char *file, int line)
{
}

AptNone::~AptNone()
{
}

AptValue::~AptValue()
{
}

void AptValue::toString(char *out) const
{
    EAStringC text;
    toString(text);
    strcpy(out, text.c_str());
}

void AptValueShutdownRemaining()
{
    gpUndefinedValue->ForceDelete();
    gpExternValue->ForceDelete();
}

// "name=value&name=value" from the members, without the two the runtime keeps for itself.
EAStringC AptValue::urlEncode()
{
    EAStringC result;
    if (!getIsDefined())
        return result;
    AptNativeHash *hash = GetNativeHashVirtual();
    if (!hash)
        return result;
    EAStringC value;
    for (AptHashItem *item = hash->GetFirstItem(); item; item = hash->GetNextItem(item)) {
        if (!item->mKey.EqualNoCaseInline(*StringPool::GetString(0)) && !item->mKey.EqualNoCaseInline(*StringPool::GetString(0x78))) {
            item->mValue->toString(value);
            result += item->mKey;
            result += "=";
            result += value;
            result += "&";
        }
    }
    result.EndWithRemove("&");
    return result;
}

EAStringC AptValue::urlEncodeCustomRender()
{
    EAStringC result;
    if (!getIsDefined())
        return result;
    AptNativeHash *hash = GetNativeHashVirtual();
    if (!hash)
        return result;
    EAStringC value;
    for (AptHashItem *item = hash->GetFirstItem(); item; item = hash->GetNextItem(item)) {
        EAStringC name(item->mKey);
        if (name[0] == '_') {
            const char *rest = name.c_str() + 1;
            if (strcmp(rest, "_proto__") == 0)
                continue;
            if (strcmp(rest, "type") == 0)
                continue;
            AptValue *member = item->mValue;
            if (!member->isNativeFunction()) {
                member->toString(value);
                result += name;
                result += "=";
                result += value;
                result += "&";
            }
        }
    }
    result.EndWithRemove("&");
    return result;
}
