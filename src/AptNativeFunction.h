#ifndef APTNATIVEFUNCTION_H
#define APTNATIVEFUNCTION_H

#pragma interface

#include "AptObject.h"

// Wii: AptNativeFunction (type 9), a script function that is C++ code: a built-in class's
// method. Its destructor (0x381748) is implicit, so it is not written here.
class AptNativeFunction : public AptObject {
public:
    typedef AptValue *(*Method)(AptValue *self, int count);

    Method mMethod; // 0x24

    AptNativeFunction(Method method) : AptObject((AptVirtualFunctionTable_Indices)9, 8) { mMethod = method; }
};

// In objectMemberLookup: returns a method's object, made the first time a script asks for it
// and kept until CleanNativeFunctions. The line numbers are the original's.
#define APT_NATIVE_METHOD(method, file, line)                         \
    if (!psMethod_##method) {                                         \
        psMethod_##method = new AptNativeFunction(sMethod_##method);  \
        psMethod_##method->setGCRoot(1);                              \
        psMethod_##method->AddRef(__PRETTY_FUNCTION__, file, line);   \
    }                                                                 \
    return psMethod_##method;

#define APT_RELEASE_NATIVE_METHOD(method, file, line)                 \
    if (psMethod_##method) {                                          \
        psMethod_##method->Release(__PRETTY_FUNCTION__, file, line);  \
        psMethod_##method = 0;                                        \
    }

#endif
