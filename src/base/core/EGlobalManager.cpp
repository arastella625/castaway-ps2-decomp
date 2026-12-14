#include "base/core/EGlobalManager.h"

void EGlobalManager::ShutdownIfIncomplete()
{
    if (!m_shutdownComplete) {
        Shutdown();
    }
}
