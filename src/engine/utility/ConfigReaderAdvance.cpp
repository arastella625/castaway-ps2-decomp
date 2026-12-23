#include "engine/utility/ConfigReader.h"

// The out-of-line copies of two members that ConfigReader.cpp inlines.
static inline bool IsWhiteSpace(char c)
{
    bool result = false;
    if (c == ' ' || c == '\t')
        result = true;
    return result;
}

void ConfigReader::AdvancePastWhiteSpace(char *&text)
{
    while (IsWhiteSpace(*text) && *text)
        text++;
}

void ConfigReader::AdvanceToNextLine(char *&text)
{
    while (*text != '\r' && *text != '\n' && *text)
        text++;
    if (*text == '\r')
        text++;
    if (*text == '\n')
        text++;
}
