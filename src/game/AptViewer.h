#ifndef GAME_APTVIEWER_H
#define GAME_APTVIEWER_H

#include "common/types.h"

class EController;

// Wii: AptViewer, the Flash (Apt) player the UI targets drive. Only what callers use; the names
// are Wii's. game/simulator/core2/cSimulator.cpp has its own view of the class from before
// this header.
class AptViewer {
public:
    EController *GetPlayersController() const; // 0x344EC8
    // Calls the ActionScript function name with count string arguments after count.
    // void: the callers reuse v0 straight after it (MODTarget::ShowMood, TIRTarget::TransitionIn).
    void NewCallFunction(const char *name, char *result, const char *target, int count, ...); // 0x306610
};

extern AptViewer *_gpAptViewer; // 0x52570C

// Wii: SimsAptMalloc(unsigned long), the allocator for strings handed to Apt. A 32-bit size:
// on the EE long is 64 bits, and MMUTarget::GetLotListItemName passes (length + 1) << 1 with no
// widening.
void *SimsAptMalloc(unsigned int size); // 0x344028
void SimsAptFreeFunc(void *p);          // 0x344060
// Wii: UTF8ToUCS2, length bytes of text into 16-bit characters at out.
void UTF8ToUCS2(char *text, int length, u16 *out); // 0x3444A8

#endif
