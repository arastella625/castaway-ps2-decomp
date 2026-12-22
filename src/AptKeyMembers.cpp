// AptKey's members (Wii: AptMiscObjects.cpp), in a file of their own because the rebuild takes
// only one switch table per object.
#include "AptMembersIndex.h"
#include "AptMiscObjects.h"
#include "_Apt.h"
#include "AptInteger.h"
#include "EAStringC.h"
#include "AptNativeFunction.h"

#define APTMISCOBJECTS_CPP APT_SOURCE_DIR "AptMiscObjects.cpp"

inline int AptValue::isKey() const
{
    int result = 0;
    if (getVtblIndex() == 0x18 && !isUndefined())
        result = 1;
    return result;
}

void AptKey::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(isDown, APTMISCOBJECTS_CPP, 0x1a8)
    APT_RELEASE_NATIVE_METHOD(isToggled, APTMISCOBJECTS_CPP, 0x1a9)
    APT_RELEASE_NATIVE_METHOD(getCode, APTMISCOBJECTS_CPP, 0x1aa)
    APT_RELEASE_NATIVE_METHOD(getController, APTMISCOBJECTS_CPP, 0x1ab)
    APT_RELEASE_NATIVE_METHOD(addListener, APTMISCOBJECTS_CPP, 0x1ac)
    APT_RELEASE_NATIVE_METHOD(removeListener, APTMISCOBJECTS_CPP, 0x1ad)
    APT_RELEASE_NATIVE_METHOD(getAnalogStickInfo, APTMISCOBJECTS_CPP, 0x1ae)
    APT_RELEASE_NATIVE_METHOD(getAscii, APTMISCOBJECTS_CPP, 0x1af)
}

// The key codes are Flash's, the same as Windows' virtual key codes.
AptValue *AptKey::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member =
        context && context->isKey() ? KeyMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1: // BACKSPACE
            return AptInteger::Create(0x8);
        case 2: // CAPSLOCK
            return AptInteger::Create(0x14);
        case 3: // CONTROL
            return AptInteger::Create(0x11);
        case 4: // DELETEKEY
            return AptInteger::Create(0x2e);
        case 5: // DOWN
            return AptInteger::Create(0x28);
        case 6: // END
            return AptInteger::Create(0x23);
        case 7: // ENTER
            return AptInteger::Create(0xd);
        case 8: // ESCAPED
            return AptInteger::Create(0x1b);
        case 9: // HOME
            return AptInteger::Create(0x24);
        case 10: // INSERT
            return AptInteger::Create(0x2d);
        case 11: // LEFT
            return AptInteger::Create(0x25);
        case 12: // PGDN
            return AptInteger::Create(0x22);
        case 13: // PGUP
            return AptInteger::Create(0x21);
        case 14: // RIGHT
            return AptInteger::Create(0x27);
        case 15: // SHIFT
            return AptInteger::Create(0x10);
        case 16: // SPACE
            return AptInteger::Create(0x20);
        case 17: // TAB
            return AptInteger::Create(0x9);
        case 18: // UP
            return AptInteger::Create(0x26);
        case 100:
            APT_NATIVE_METHOD(isDown, APTMISCOBJECTS_CPP, 0x216)
        case 101:
            APT_NATIVE_METHOD(isToggled, APTMISCOBJECTS_CPP, 0x21a)
        case 102:
            APT_NATIVE_METHOD(getCode, APTMISCOBJECTS_CPP, 0x21e)
        case 103:
            APT_NATIVE_METHOD(getController, APTMISCOBJECTS_CPP, 0x222)
        case 104:
            APT_NATIVE_METHOD(addListener, APTMISCOBJECTS_CPP, 0x226)
        case 105:
            APT_NATIVE_METHOD(removeListener, APTMISCOBJECTS_CPP, 0x22a)
        case 106:
            APT_NATIVE_METHOD(getAnalogStickInfo, APTMISCOBJECTS_CPP, 0x22e)
        case 107:
            APT_NATIVE_METHOD(getAscii, APTMISCOBJECTS_CPP, 0x232)
        }
    }
    return 0;
}
