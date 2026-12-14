#include "base/core/EGlobalManager.h"

// The key function: this file emits the vtable (0x4FEB90) and the destructor's out-of-line copy.
bool EGlobalManagerClient::ManagedStartup()
{
    return true;
}

void EGlobalManagerClient::ManagedShutdown()
{
}
