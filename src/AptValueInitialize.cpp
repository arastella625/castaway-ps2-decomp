// The rest of AptValue.cpp: the values every script starts with, made and freed. Kept apart
// because its string functions come before EAStringC's inline bodies.
#define EASTRINGC_DEFER_INLINES
#include "AptValueNoGC.h"
#include "AptGlobal.h"
#include "AptMiscObjects.h"
#include "AptActionInterpreter.h"
#include "AptRenderingContext.h"
#include "_Apt.h"
#include "AptString.h"
#include "Apt.h"

void AptExtern::AddRef(const char *function, const char *file, int line)
{
}

void AptExtern::Release(const char *function, const char *file, int line)
{
}

int AptExtern::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    EAStringC text;
    value->toString(text);
    gAptFuncs.mSetExternMember(name->GetCString(), text.ToCString());
    return 1;
}

#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptBoolean.h"
#include "AptNativeFunction.h"
#include "StringPool.h"

#define APTVALUE_CPP APT_SOURCE_DIR "AptValue.cpp"

extern "C" void *memset(void *out, int value, unsigned int size);

// Wii: the built-in classes' constructor: new makes the object, so nothing is left to do.
AptValue *_constructorObject(AptValue *self, int count)
{
    return gpUndefinedValue;
}

// Object.registerClass(name, class): the class a movie's exported clip of that name gets.
AptValue *_gObjRegistrationFunc(AptValue *self, int count)
{
    if (count != 2)
        return AptBoolean::Create(false);
    AptValue *name = gAptActionInterpreter.stackAt(0);
    if (name->getIsDefined() && name->isString()) {
        AptValue *value = gAptActionInterpreter.stackAt(1);
        if (name->isUndefined())
            return AptBoolean::Create(false);
        if (!gpObjRegistrationHash)
            gpObjRegistrationHash = new AptNativeHash(8);
        if (value->isNone())
            gpObjRegistrationHash->Unset(name->c_string()->GetInternalString());
        else
            gpObjRegistrationHash->Set(name->c_string()->GetInternalString(), value);
        return AptBoolean::Create(true);
    }
    return AptBoolean::Create(false);
}

// Lists a built-in class in _global.
#define APT_BUILT_IN_CLASS(name)                                                   \
    gpGlobalGlobalObject->Set(StringPool::GetString(name), new AptNativeFunction(_constructorObject))

// Gives it a prototype, whose own is Object's.
#define APT_BUILT_IN_PROTOTYPE(name)                                               \
    {                                                                              \
        AptValue *constructor = gpGlobalGlobalObject->Lookup(StringPool::GetString(name)); \
        AptValue *prototype = new AptPrototype;                                    \
        constructor->GetNativeHashVirtual()->SetPrototype(prototype);              \
        constructor->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);      \
        constructor->setGCRoot(1);                                                 \
        prototype->setGCRoot(1);                                                   \
    }

void _constructBuiltInObjects()
{
    gpValuesToRelease->ReleaseValues();
    APT_BUILT_IN_CLASS(0x64);
    APT_BUILT_IN_CLASS(0x21);
    APT_BUILT_IN_CLASS(0x99);
    APT_BUILT_IN_CLASS(0x2c);
    APT_BUILT_IN_CLASS(0x31);
    APT_BUILT_IN_CLASS(0xa3);
    APT_BUILT_IN_CLASS(0x5e);
    APT_BUILT_IN_CLASS(0xaf);
    APT_BUILT_IN_CLASS(0x5a);
    APT_BUILT_IN_CLASS(0x32);
    APT_BUILT_IN_CLASS(0x9d);

    {
        AptValue *constructor = gpGlobalGlobalObject->Lookup(StringPool::GetString(0x64));
        gpObjectPrototype = new AptPrototype;
        constructor->GetNativeHashVirtual()->SetPrototype(gpObjectPrototype);
        gpGlobalObjectPrototype = gpObjectPrototype;
        constructor->setGCRoot(1);
        gpObjectPrototype->setGCRoot(1);
    }
    APT_BUILT_IN_PROTOTYPE(0x21);
    APT_BUILT_IN_PROTOTYPE(0x99);
    APT_BUILT_IN_PROTOTYPE(0x2c);
    APT_BUILT_IN_PROTOTYPE(0x31);
    APT_BUILT_IN_PROTOTYPE(0xa3);
    {
        AptValue *constructor = gpGlobalGlobalObject->Lookup(StringPool::GetString(0x5e));
        AptValue *prototype = new AptPrototype;
        gpGlobalMovieclipPrototype = prototype;
        constructor->setGCRoot(1);
        prototype->setGCRoot(1);
        constructor->GetNativeHashVirtual()->SetPrototype(prototype);
        constructor->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    }
    APT_BUILT_IN_PROTOTYPE(0xaf);
    APT_BUILT_IN_PROTOTYPE(0x5a);
    APT_BUILT_IN_PROTOTYPE(0x32);
    APT_BUILT_IN_PROTOTYPE(0x9d);

    gpObjRegistrationFunc = new AptNativeFunction(_gObjRegistrationFunc);
    gpObjRegistrationFunc->setGCRoot(1);
    gpObjRegistrationFunc->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2c9);
    gpValuesToRelease->ReleaseValues();
}

#define APT_GLOBAL_FUNCTION(value, method, line)                                   \
    value = new AptNativeFunction(AptActionInterpreter::method);                   \
    value->setGCRoot(1);                                                           \
    value->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, line)

void AptValueInitialize()
{
    gpUndefinedValue = new AptNone;
    gpRenderingContext = new AptRenderingContext;
    gpExternValue = new AptExtern;
    gpGlobalMathObject = new AptMathObj;
    gpGlobalMathObject->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2dc);
    gpGlobalKeyObject = new AptKey;
    gpGlobalKeyObject->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2df);
    gpGlobalStageObject = new AptStage;
    gpGlobalStageObject->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2e7);
    gpGlobalGlobalObject = new AptGlobal;
    gpGlobalGlobalObject->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2eb);
    gpGlobalExtensionObject = new AptGlobalExtensionObject;
    gpGlobalExtensionObject->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2ed);
    AptString *string = AptString::Create();
    gpGlobalStringObject = string;
    gpGlobalStringObject->setGCRoot(1);
    gpGlobalStringObject->AddRef(__PRETTY_FUNCTION__, APTVALUE_CPP, 0x2f2);
    gpObjRegistrationHash = 0;
    _constructBuiltInObjects();
    gIdentityCXForm.mMul[0] = 1.0f;
    gIdentityCXForm.mMul[1] = 1.0f;
    gIdentityCXForm.mMul[2] = 1.0f;
    gIdentityCXForm.mMul[3] = 1.0f;
    gIdentityCXForm.mAdd[0] = 0.0f;
    gIdentityCXForm.mAdd[1] = 0.0f;
    gIdentityCXForm.mAdd[2] = 0.0f;
    gIdentityCXForm.mAdd[3] = 0.0f;
    gIdentityMatrix.a = 1.0f;
    gIdentityMatrix.b = 0.0f;
    gIdentityMatrix.c = 0.0f;
    gIdentityMatrix.d = 1.0f;
    gIdentityMatrix.tx = 0.0f;
    gIdentityMatrix.ty = 0.0f;
    APT_GLOBAL_FUNCTION(gpCBsetInterval, cbCallMethod_setInterval, 0x30d);
    APT_GLOBAL_FUNCTION(gpCBclearInterval, cbCallMethod_clearInterval, 0x310);
    APT_GLOBAL_FUNCTION(gpCBisNaN, cbCallMethod_isNaN, 0x313);
    APT_GLOBAL_FUNCTION(gpCBunescape, cbCallMethod_unescape, 0x316);
    APT_GLOBAL_FUNCTION(gpCBescape, cbCallMethod_escape, 0x319);
    APT_GLOBAL_FUNCTION(gpCBboolean, cbCallMethod_boolean, 0x31c);
    APT_GLOBAL_FUNCTION(gpASSetPropFlags, cbCallMethod_ASSetPropFlags, 0x321);
    memset(gAptActionInterpreter.field_0x40, 0, sizeof(gAptActionInterpreter.field_0x40));
    gpValuesToRelease->ReleaseValues();
}

#define APT_FREE_GLOBAL(value, line)                                               \
    value->DestroyGCPointers();                                                    \
    value->Release(__PRETTY_FUNCTION__, APTVALUE_CPP, line);                       \
    value = 0

void AptValueShutdown(int force)
{
    if (gpObjRegistrationHash) {
        gpObjRegistrationHash->DestroyGCPointers();
        delete gpObjRegistrationHash;
        gpObjRegistrationHash = 0;
    }
    APT_FREE_GLOBAL(gpGlobalExtensionObject, 0x339);
    APT_FREE_GLOBAL(gpGlobalGlobalObject, 0x33c);
    APT_FREE_GLOBAL(gpGlobalMathObject, 0x344);
    APT_FREE_GLOBAL(gpGlobalKeyObject, 0x348);
    APT_FREE_GLOBAL(gpGlobalStageObject, 0x352);
    APT_FREE_GLOBAL(gpGlobalStringObject, 0x357);
    delete gpRenderingContext;
    APT_FREE_GLOBAL(gpCBsetInterval, 0x35d);
    APT_FREE_GLOBAL(gpCBclearInterval, 0x360);
    APT_FREE_GLOBAL(gpCBisNaN, 0x363);
    APT_FREE_GLOBAL(gpCBunescape, 0x366);
    APT_FREE_GLOBAL(gpCBescape, 0x369);
    APT_FREE_GLOBAL(gpCBboolean, 0x36c);
    APT_FREE_GLOBAL(gpASSetPropFlags, 0x370);
    APT_FREE_GLOBAL(gpObjRegistrationFunc, 0x374);
}

AptExtern::~AptExtern()
{
}
