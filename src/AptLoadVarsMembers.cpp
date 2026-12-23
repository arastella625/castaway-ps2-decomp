// AptLoadVars's members (Wii: AptMiscObjects.cpp), in a file of their own because the rebuild
// takes only one switch table per object.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptMiscObjects.h"
#include "_Apt.h"
#include "AptBoolean.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptNativeFunction.h"

#define APTMISCOBJECTS_CPP APT_SOURCE_DIR "AptMiscObjects.cpp"

AptValue *AptLoadVars::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? LoadVarsMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1:
            APT_NATIVE_METHOD(load, APTMISCOBJECTS_CPP, 0x3f5)
        case 2:
            APT_NATIVE_METHOD(send, APTMISCOBJECTS_CPP, 0x3f9)
        case 3:
            APT_NATIVE_METHOD(sendAndLoad, APTMISCOBJECTS_CPP, 0x3fd)
        case 4:
            APT_NATIVE_METHOD(getBytesTotal, APTMISCOBJECTS_CPP, 0x401)
        case 5:
            APT_NATIVE_METHOD(getBytesLoaded, APTMISCOBJECTS_CPP, 0x405)
        case 6: // loaded
            return AptBoolean::Create(mLoaded != 0);
        case 7:
            APT_NATIVE_METHOD(toString, APTMISCOBJECTS_CPP, 0x40e)
        case 8: { // contentType
            AptString *text = AptString::Create();
            text->cpy("application/x-www-form-urlencoded");
            return text;
        }
        }
    }
    return 0;
}

void AptLoadVars::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(load, APTMISCOBJECTS_CPP, 0x447)
    APT_RELEASE_NATIVE_METHOD(send, APTMISCOBJECTS_CPP, 0x448)
    APT_RELEASE_NATIVE_METHOD(sendAndLoad, APTMISCOBJECTS_CPP, 0x449)
    APT_RELEASE_NATIVE_METHOD(getBytesTotal, APTMISCOBJECTS_CPP, 0x44a)
    APT_RELEASE_NATIVE_METHOD(getBytesLoaded, APTMISCOBJECTS_CPP, 0x44b)
    APT_RELEASE_NATIVE_METHOD(toString, APTMISCOBJECTS_CPP, 0x44c)
}
