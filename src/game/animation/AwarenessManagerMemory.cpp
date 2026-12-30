#include "game/animation/AwarenessManager.h"

// Starts the clip picked by MemoryAwarenessCheck once the Sim stands still. In a file of its own
// for its jump table.
void AwarenessManager::handleMemoryAwarenessAnimation(u32 state)
{
    switch (state) {
    case 0:
    case 5:
    case 6:
    case 8:
    case 9:
    case 0xa:
    case 0xb:
    case 0xc:
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x11:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 7:
    case 0x10:
        if (mFlags & 0x10)
            StartMemoryAwarenessAnimation(field_0x20, field_0x1c);
        break;
    }
}
