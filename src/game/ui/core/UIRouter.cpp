#include "game/ui/core/UIRouter.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "common/StringFunctions.h"

// String arrays, not literals: strcpy from a literal is expanded inline, and the game calls it.
static const char sQd[] = "qd:";
static const char sUidb[] = "uidb:";
static const char sAudio[] = "audio:";

// The command's key is the name, at most 63 characters, or just its prefix.
int UIRouter::GetVariable(const char *name)
{
    char key[0x40];
    int length = strlen(name);
    if (length == 0)
        return 0;
    if (length >= 0x40)
        length = 0x3f;
    strncpy(key, name, length + 1);
    if (length == 0x3f)
        key[0x3f] = 0;
    if (strncmp(sQd, name, 3) == 0)
        strcpy(key, sQd);
    else if (strncmp(sUidb, name, 5) == 0)
        strcpy(key, sUidb);
    return (int)mGetCommands->ExecuteCommand(key, name);
}

// BUG: "uidb:" is compared over 4 characters, so any "uidb" name takes the prefix.
void UIRouter::SetVariable(const char *name, const char *value)
{
    char key[0x40];
    int length = strlen(name);
    if (length == 0)
        return;
    length = length < 0x40 ? length : 0x3f;
    strncpy(key, name, length + 1);
    if (length == 0x3f)
        key[0x3f] = 0;
    if (strncmp(sUidb, name, 4) == 0)
        strcpy(key, sUidb);
    else if (strncmp(sAudio, name, 6) == 0)
        strcpy(key, sAudio);
    mSetCommands->ExecuteCommand(key, name, value);
}

// Not matched: 3 of 25 words, all the register of UIObjectBase's vtable address (v1 in the game,
// v0 here). Tried: the viewer through _globals and through _gpAptViewer, and in a local.
#ifdef NON_MATCHING
UIRouter::~UIRouter()
{
    _globals.mAptViewer->NewRemoveMessageHandler(this);
}
#endif

UIRouter::UIRouter()
{
    mGetCommands = GetVariableCommandTable::Instance();
    mSetCommands = SetVariableCommandTable::Instance();
    _globals.mAptViewer->NewSetMessageHandler(this);
}
