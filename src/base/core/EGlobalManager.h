#ifndef BASE_CORE_EGLOBALMANAGER_H
#define BASE_CORE_EGLOBALMANAGER_H

#include "common/types.h"

class EGlobalManagerClient;

// Wii: EGlobalManager, a static table of the subsystems (EGraphics among them) that start up and
// shut down together. Register appends a client and its priority to m_clients.
class EGlobalManager {
public:
    static void Register(EGlobalManagerClient *client, int priority); // 0x3DA828
    static bool Startup();                                            // 0x3C73E8
    static void Shutdown();                                           // 0x3DA858

    // A word on PS2 (lw); a byte on the Wii.
    static int m_shutdownComplete; // 0x49FD04
    static int m_startupComplete;  // 0x49FD00
    static int m_nClients;          // 0x49FD08
    static int m_nStartedUpClients; // 0x49FD0C

    struct Client {
        EGlobalManagerClient *mClient; // 0x0
        int mPriority;                 // 0x4
    };
    static Client m_clients[]; // 0x5B9218
};

// Wii: EGlobalManagerClient, the base of every registered subsystem. Only the vptr; the
// Wii constructor stores its vtable and calls Register.
class EGlobalManagerClient {
public:
    EGlobalManagerClient() {}
    EGlobalManagerClient(int priority) { EGlobalManager::Register(this, priority); }
    // Inline: every client's destructor repeats this body (EGraphics::~EGraphics stores this
    // class's vtable, then calls the helper).
    virtual ~EGlobalManagerClient() { ShutdownIfIncomplete(); }
    virtual bool ManagedStartup();
    virtual void ManagedShutdown();

    // Wii: the destructor tests m_shutdownComplete and calls Shutdown inline. PS2 calls this
    // out-of-line copy (0x3E0570) from every client's destructor, with the client in a0
    // (EFileSystem's), so it is a member here. The name is ours.
    void ShutdownIfIncomplete();
};

#endif
