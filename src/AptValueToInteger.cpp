#include "AptValue.h"
#include "_Apt.h"
#include "AptString.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "AptBoolean.h"
#include "Apt.h"

extern "C" long strtol(const char *text, char **end, int base); // 0x480E50
extern "C" int atoi(const char *text);                          // 0x47D128

// Apart from AptValue.cpp because the rebuild places one jump table per file, as toBool and
// toFloat are.
int AptValue::toInteger() const
{
    if (isUndefined())
        return 0;
    switch (getVtblIndex()) {
    case 1:
    case 42: {
        EAStringC *text = c_string()->GetInternalString();
        if ((int)text->Size() > 2 && (*text)[0] == '0' && (*text)[1] == 'x')
            return strtol(text->c_str(), 0, 16);
        return atoi(text->c_str());
    }
    case 5:
        return ((const AptBoolean *)this)->mValue;
    case 7:
        return c_integer()->GetInt();
    case 6:
        return (int)c_float()->GetFloat();
    }
    return this != gpUndefinedValue;
}
