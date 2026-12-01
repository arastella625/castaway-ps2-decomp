#include "common/EString.h"
#include "common/StringFunctions.h"

void EString::SetToNull()
{
    data = m_null;
}

int EString::GetLength() const
{
    return strlen(data);
}

// Wii: ASCII only, in place.
EString &EString::MakeUpper()
{
    for (char *p = data; *p; p++) {
        if (*p >= 'a' && *p <= 'z') {
            *p -= 0x20;
        }
    }
    return *this;
}

EString &EString::MakeLower()
{
    strlwr(data);
    return *this;
}
