#include "game/ui/targets/tsc5/KBXTarget.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"
#include "game/AptViewer.h"

// An empty string for Apt, whatever the name. The length is taken and dropped, as on the Wii.
char *KBXTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x80);
    memset(value, 0, 0x80);
    strlen(value);
    return value;
}

// Clears a 0x2000-byte buffer it never uses, as on the Wii.
int KBXTarget::GetLocalizable(const char *name)
{
    u16 buffer[0x1000];
    memset(buffer, 0, sizeof(buffer));
    return 0;
}
