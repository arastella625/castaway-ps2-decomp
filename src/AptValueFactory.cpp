#include "AptValueFactory.h"
#include "AptString.h"

AptValue *AptValueFactory::CreateString(const char *text)
{
    return AptString::Create(text);
}
