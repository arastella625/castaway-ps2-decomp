#define APTOBJECT_DEFINES_DESTRUCTOR
#include "AptObject.h"
#include "AptArray.h"

#define APTOBJECT_CPP APT_SOURCE_DIR "AptObject/AptObject.cpp"
#define APTOBJECT_HEADER APT_SOURCE_DIR "AptObject/AptObject.h"

void AptPrototype::DestroyGCPointers()
{
    if (mSuperConstructor)
        mSuperConstructor->Release(__PRETTY_FUNCTION__, APTOBJECT_CPP, 0x33);
    mSuperConstructor = 0;
    AptValueWithHash::DestroyGCPointers();
}

void AptPrototype::RegisterReferences() const
{
    AptValueWithHash::RegisterReferences();
    if (mSuperConstructor)
        sReferenceRegistrationCb(this, mSuperConstructor, "SuperConstructor");
}

// A script's Object.registerClass.
AptValue *AptObject::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    if (*name == "registerClass")
        return gpObjRegistrationFunc;
    return 0;
}

void AptObject::RegisterReferences() const
{
    AptValueWithHash::RegisterReferences();
}

void AptObject::DestroyGCPointers()
{
    AptValueWithHash::DestroyGCPointers();
}

// The interfaces an ActionScript 2 class implements, kept as an array member. The setter's
// name is "__INTERFACEs__" and the getters' "__INTERFACES__", in the Wii as well, so the
// lookups never find what the setter stored.
// BUG: the setter's member name differs in case from the one the getters look up.
void AptObject::SetImplementedObjects(AptArray *interfaces, int count)
{
    EAStringC name("__INTERFACEs__");
    mHash.Set(&name, (AptValue *)interfaces);
    mNumImplementedObjects = count;
}

AptArray *AptObject::GetImplementedObjects(int *count) const
{
    *count = mNumImplementedObjects;
    if (mNumImplementedObjects) {
        EAStringC name("__INTERFACES__");
        AptArray *interfaces = mHash.Lookup(&name)->c_array();
        return interfaces;
    }
    return 0;
}

// Is object on this object's prototype chain, or one of the interfaces it implements?
int AptObject::DoesImplementObject(AptValue *object) const
{
    // An if around a do-while: the game tests proto once before the loop and again at its
    // bottom, which a plain while does not give here.
    AptValue *proto = mHash.Get__Proto__();
    if (proto) {
        do {
            if (proto == object)
                return 1;
            if (!proto->ContainsNativeHashVirtual())
                break;
            proto = proto->GetNativeHashVirtual()->Get__Proto__();
        } while (proto);
    }
    if (mNumImplementedObjects) {
        EAStringC name("__INTERFACES__");
        AptArray *interfaces = mHash.Lookup(&name)->c_array();
        for (unsigned int i = 0; i < mNumImplementedObjects; i++) {
            if (interfaces->GetAt(i) == object)
                return 1;
        }
    }
    return 0;
}

// "__constructor__" reads and writes the super constructor; anything else falls through to
// AptValue, whose lookup and set return 0 and are inlined here.
AptValue *AptPrototype::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    if (name->Equal("__constructor__"))
        return GetSuperConstructor();
    return 0;
}

int AptPrototype::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    if (name->Equal("__constructor__")) {
        SetSuperConstructor(value);
        return 1;
    }
    return 0;
}

AptValue *AptPrototype::GetSuperConstructor() const
{
    return mSuperConstructor;
}

void AptPrototype::SetSuperConstructor(AptValue *value)
{
    AptValue *old = mSuperConstructor;
    mSuperConstructor = value;
    if (value)
        value->AddRef(__PRETTY_FUNCTION__, APTOBJECT_HEADER, 0xda);
    if (old)
        old->Release(__PRETTY_FUNCTION__, APTOBJECT_HEADER, 0xdb);
}

AptPrototype::~AptPrototype()
{
}

void AptObject::setHasClass(int hasClass)
{
    mHasClass = hasClass != 0;
}

int AptObject::getHasClass() const
{
    return mHasClass;
}

AptObject::~AptObject()
{
}

int EAStringC::Equal(const char *text) const
{
    return strcmp(GetBuffer(), text) == 0;
}
