#include "engine/utility/ConfigReader.h"

bool ConfigReader::GetStringValue(int section, int item, const char *&value)
{
    value = GetValue(section, item);
    return value != 0;
}
