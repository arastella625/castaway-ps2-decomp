#ifndef GAME_APTVIEWER_H
#define GAME_APTVIEWER_H

#include "common/types.h"
#include "game/simulator/core/Lot.h"

// Wii: AptViewer, the Flash player (game/unity on Wii); _globals.mAptViewer is the one
// instance. Only what the UI code calls is declared, and the return types are guesses: the
// UIObjectBase wrappers neither use nor change the result.
class AptViewer {
public:
    // The argument list must be `const char *const *`: CURTarget::UpdateFlashWithPosition builds
    // it as a `const char *const []`, which g++ copies twice on the stack.
    void NewCallFunction2(const char *a, char *b, const char *c, int d,
                          const char *const *e) const; // 0x344AE0
    // Calls a Flash function with count arguments after the fourth; UIReflow passes the method
    // name and the command. The return type is a guess.
    void NewCallFunction(const char *a, char *b, const char *c, int count, ...); // 0x306610
    // A button filter limits which controller commands reach Flash. Push returns its id or 0.
    u32 PushAptButtonFilter(const char *name);                // 0x344D18
    void PopAptButtonFilter(u32 id);                          // 0x3078A8
    void AddCmdToAptButtonFilter(u32 id, ECTRL_CMD cmd);      // 0x344DD8
    void RemoveCmdFromAptButtonFilter(u32 id, ECTRL_CMD cmd); // 0x344E38
};

// Wii: _gpAptViewer, the same viewer as _globals.mAptViewer; UIReflow reads this one.
extern AptViewer *_gpAptViewer; // 0x52570C

// Wii: SimsAptMalloc__FUl (game/unity), memory for strings a UI target hands to Flash. The size is a
// size_t: unsigned long on Wii, but a 32-bit unsigned int here, where long is 64 bits (a size
// computed with sizeof is not zero-extended in FCMTarget::GetLocalizable).
void *SimsAptMalloc(unsigned int size); // 0x344028
void SimsAptFreeFunc(void *memory);      // 0x344060

#endif
