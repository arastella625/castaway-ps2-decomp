// AptValue::toString (Wii: AptValue.cpp), in a file of its own because the rebuild takes only
// one switch table per object.
#include "AptValueNoGC.h"
#include "_Apt.h"
#include "AptActionInterpreter.h"
#include "AptArray.h"
#include "AptBoolean.h"
#include "AptDate.h"
#include "AptFloat.h"
#include "AptInteger.h"
#include "AptMiscObjects.h"
#include "AptNativeFunction.h"
#include "AptString.h"
#include "StringPool.h"

extern "C" int sprintf(char *out, const char *format, ...);
extern "C" double fmod(double x, double y);

// The text a script sees when it uses the value as a string.
void AptValue::toString(EAStringC &out) const
{
    char text[128];
    if (isUndefined()) {
        out.Clear();
        return;
    }
    switch (getVtblIndex()) {
    case 1:
    case 0x2a:
        out = *c_string()->GetInternalString();
        break;
    case 5:
        if (((const AptBoolean *)this)->mValue)
            out = *StringPool::GetString(0xa8);
        else
            out = *StringPool::GetString(0x34);
        break;
    case 7:
        sprintf(text, "%d", ((const AptInteger *)this)->mValue);
        out = EAStringC(text);
        break;
    case 6:
        if (fmod(((const AptFloat *)this)->mValue, 1.0) == 0.0)
            sprintf(text, "%d", (int)((const AptFloat *)this)->mValue);
        else
            sprintf(text, "%f", ((const AptFloat *)this)->mValue);
        out = EAStringC(text);
        break;
    case 0x16:
        ((AptArray *)this)->toString(out, ",");
        break;
    case 0x15:
        out = EAStringC("[sound]");
        break;
    case 9:
        sprintf(text, "[native function 0x%08x]", ((const AptNativeFunction *)this)->mMethod);
        out = EAStringC(text);
        break;
    case 0x2b:
    case 0x2c:
    case 0x2d:
        out = EAStringC("[function]");
        break;
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1a:
    case 0x1b:
    case 0x1f:
    case 0x23:
    case 0x24:
    case 0x27:
        out = EAStringC("[object Object]");
        break;
    case 0x20:
    case 0x21:
    case 0x22:
        out = EAStringC("[object]");
        break;
    case 0x1c:
        out = EAStringC("[object (prototype)]");
        break;
    case 0x1d:
        ((AptDate *)this)->toString(out);
        break;
    case 0x1e:
        out = EAStringC("[MovieClip]");
        break;
    case 4:
        out = EAStringC("[Register]");
        break;
    case 8:
        out = EAStringC("[Lookup]");
        break;
    case 0xb:
        out = EAStringC("[Extern]");
        break;
    case 0x14:
        out = EAStringC("[FrameStack]");
        break;
    case 0x25:
        out = EAStringC("[Extension]");
        break;
    case 0x26:
        out = EAStringC("[GlobalExtension]");
        break;
    case 0x29:
        out = ((const AptError *)this)->mMessage;
        break;
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x12:
    case 0x13:
        AptActionInterpreter::getName(c_cih(false), out);
        break;
    default:
        sprintf(text, "[Type=0x%X]", getVtblIndex());
        out = EAStringC(text);
        break;
    }
}
