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

// Wii: SimsAptMalloc, the allocator for strings handed to Apt.
void *SimsAptMalloc(unsigned long size); // 0x344028

#endif
