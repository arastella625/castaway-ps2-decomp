#ifndef BASE_CORE_EGLOBALMANAGER_H
#define BASE_CORE_EGLOBALMANAGER_H

#include "common/types.h"

class EGlobalManagerClient;

// Wii: EGlobalManager, a static table of the subsystems (EGraphics among them) that start up and
// shut down together. Register appends a client and its priority to m_clients.
class EGlobalManager {
public:
    static void Register(EGlobalManagerClient *client, int priority); // 0x3DA828
    static void Shutdown();                                           // 0x3DA858
    // Wii: the client destructor tests m_shutdownComplete and calls Shutdown inline. PS2 calls
    // this out-of-line copy (0x3E0570) from every client's destructor. The name is ours.
    static void ShutdownIfIncomplete();

    // A word on PS2 (lw); a byte on the Wii.
    static int m_shutdownComplete; // 0x49FD04
};

// Wii: EGlobalManagerClient, the base of every registered subsystem. Only the vptr; the
// Wii constructor stores its vtable and calls Register.
class EGlobalManagerClient {
public:
    // Inline: every client's destructor repeats this body (EGraphics::~EGraphics stores this
    // class's vtable, then calls the helper).
    virtual ~EGlobalManagerClient() { EGlobalManager::ShutdownIfIncomplete(); }
    virtual bool ManagedStartup();
    virtual void ManagedShutdown();
};

#endif
