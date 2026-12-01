#include "game/GameData.h"

void HUDTarget::SetVariable(const char *name, const char *value)
{
    SetPlayerVariable(name, value);
}

int HUDTarget::GetVariable(const char *name)
{
    return GetPlayerVariable(name);
}

int HUDTarget::GetLocalizable(const char *name)
{
    return GetPlayerLocalizable(name);
}
