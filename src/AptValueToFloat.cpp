#include "AptValue.h"
#include "_Apt.h"
#include "AptString.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "AptBoolean.h"
#include "Apt.h"

// A string that isn't a number gives 0 here, not NaN.
float AptValue::toFloat() const
{
    if (isUndefined())
        return 0.0f;
    switch (getVtblIndex()) {
    case 1:
    case 42:
        return Apt_atoff(c_string()->GetInternalString()->c_str());
    case 5:
        return ((const AptBoolean *)this)->mValue ? 1.0f : 0.0f;
    case 7:
        return (float)c_integer()->GetInt();
    case 6:
        return c_float()->GetFloat();
    }
    return this != gpUndefinedValue ? 1.0f : 0.0f;
}
