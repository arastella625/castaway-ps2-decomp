#ifndef GAME_UI_CORE_UIREFLOW_H
#define GAME_UI_CORE_UIREFLOW_H

#include "common/types.h"

// Wii: UIReflow, a batch of changes to Flash objects (position, size, visibility, tweens) that
// a UI target sends at once. Targets embed one (BBHTarget at +0xC0) or build one on the stack
// (ITBTarget::SetVariable). 0x18 bytes: the constructor clears five words and a bool, and the
// destructor frees the buffer from the main heap. Field names are ours.
class UIReflow {
public:
    void *mBuffer;   // 0x00  the block being built, from MainHeap
    int field_0x4;   // 0x04
    int field_0x8;   // 0x08
    int field_0xc;   // 0x0c
    int field_0x10;  // 0x10
    bool field_0x14; // 0x14  a byte on Wii

    UIReflow();  // 0x27CA40
    ~UIReflow(); // 0x27CA60

    void ResetVisibility(const char *name, bool visible); // 0x27CD58
    // A tween of the named object over a duration, with a callback name for Flash.
    void OpenTweenBlock(const char *name, u32 duration, u32 delay, const char *callback); // 0x275C98
    void Tween_Alpha(u32 alpha);                          // 0x276218
    void SubmitTweenBlock();                              // 0x27D190
};

#endif
