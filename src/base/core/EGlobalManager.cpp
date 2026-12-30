#include "base/core/EGlobalManager.h"

// Sorts the clients by priority, lowest first, and starts each one. A client that fails leaves
// the count where it was, so a second call carries on from it.
bool EGlobalManager::Startup()
{
    if (m_startupComplete)
        return true;
    m_startupComplete = 1;
    m_shutdownComplete = 0;
    for (int i = 0; i < m_nClients; i++) {
        for (int j = i + 1; j < m_nClients; j++) {
            Client &first = m_clients[i];
            Client &second = m_clients[j];
            if (second.mPriority < first.mPriority) {
                Client swap = first;
                first = second;
                second = swap;
            }
        }
    }
    while (m_nStartedUpClients < m_nClients) {
        if (!m_clients[m_nStartedUpClients].mClient->ManagedStartup()) {
            m_startupComplete = 0;
            return false;
        }
        m_nStartedUpClients++;
    }
    return true;
}

void EGlobalManagerClient::ShutdownIfIncomplete()
{
    if (!EGlobalManager::m_shutdownComplete) {
        EGlobalManager::Shutdown();
    }
}

void EGlobalManager::Register(EGlobalManagerClient *client, int priority)
{
    Client *entry = &m_clients[m_nClients++];
    entry->mClient = client;
    entry->mPriority = priority;
}

// In the reverse of the order they started in.
void EGlobalManager::Shutdown()
{
    if (m_shutdownComplete)
        return;
    m_shutdownComplete = 1;
    m_startupComplete = 0;
    while (m_nStartedUpClients > 0) {
        m_clients[m_nStartedUpClients - 1].mClient->ManagedShutdown();
        m_nStartedUpClients--;
    }
}
