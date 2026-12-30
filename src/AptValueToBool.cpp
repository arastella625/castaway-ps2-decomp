#include "AptValue.h"
#include "_Apt.h"
#include "AptString.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "AptBoolean.h"
#include "Apt.h"

extern "C" long strtol(const char *text, char **end, int base); // 0x480E50

// The value as a condition. Apart from AptValue.cpp because the rebuild places one jump table
// per file. Up to Flash 6 a string is true when it reads as a number other than 0; from
// Flash 7 when it is not empty.
bool AptValue::toBool() const
{
    switch (getVtblIndex()) {
    case 1:
    case 42:
        if (AptGetSwfVersion() == 7)
            return !c_string()->GetInternalString()->IsEmpty();
        else {
            EAStringC *text = c_string()->GetInternalString();
            if ((int)text->Size() > 2 && (*text)[0] == '0' && (*text)[1] == 'x')
                return strtol(text->c_str(), 0, 16) != 0;
            return Apt_atoff(c_string()->GetInternalString()->c_str()) != 0.0f;
        }
    case 5:
        return ((const AptBoolean *)this)->mValue;
    case 7:
        return c_integer()->GetInt() != 0;
    case 6:
        return c_float()->GetFloat() != 0.0f;
    }
    return this != gpUndefinedValue;
}
