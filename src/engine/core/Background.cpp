#include "engine/core/Background.h"

// Wii: a queue of 0x20 commands and a thread named "Background" with a 0x8000-byte stack from
// the main heap. The priority is 0x62 here, 0x19 on Wii. Through a named EThread pointer the
// base's address takes s0 and this s1, as in the game; through the inherited names, the
// other way round.
void BackgroundImpl::Init()
{
    mCommands.Create(0x20);
    EThread *thread = this;
    thread->mName = "Background";
    thread->Create(0x62, 0x8000, 0);
    thread->Start();
    mInitialized = 1;
}
