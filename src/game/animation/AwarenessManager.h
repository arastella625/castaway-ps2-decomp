#ifndef GAME_ANIMATION_AWARENESSMANAGER_H
#define GAME_ANIMATION_AWARENESSMANAGER_H

#include "common/types.h"
#include "common/EVec3.h"

class cXObject;

// Wii: AwarenessManager, what a Sim's animator uses to turn its head toward an object. PS2
// offsets; the Wii's are 4 more (it has something at 0 that PS2 doesn't).
class AwarenessManager {
public:
    // Bit 3 set when the object is cleared, bit 5 while there is one, bit 11 when it is killed.
    u32 mFlags;           // 0x00
    u32 pad_0x4[7];       // 0x04
    int field_0x20;       // 0x20  set to 1 with a new object
    cXObject *mObject;    // 0x24  the object the Sim is aware of
    EVec3 mTarget;        // 0x28  cleared with the object

    void Reset();                                 // 0x121A48
    int SetAwareOfObject(cXObject *object);       // 0x121F48
    int SetAwareOfObjectKilled(cXObject *object); // 0x121F90
    int ClearAwareOfObject(cXObject *object);     // 0x121FC0
    cXObject *GetAwareOfObject() { return mObject; } // Wii: a function, inlined on PS2
};

#endif
