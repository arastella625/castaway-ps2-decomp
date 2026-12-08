#ifndef GAME_UI_CORE_UIREFLOW_H
#define GAME_UI_CORE_UIREFLOW_H

#include "common/types.h"

// Wii: UIReflow, a batch of changes to Flash objects (position, size, visibility, tweens) that
// a UI target sends at once, as XML. Targets embed one (BBHTarget at +0xC0) or build one on
// the stack (ITBTarget::SetVariable). 0x18 bytes: the constructor clears five words and a bool,
// and the destructor frees the buffer from the main heap. The meaning of the words is from
// Wii's AddToBlock and ReallocateBlock: the block grows in 0x1000-byte steps. Names ours.
class UIReflow {
public:
    char *mBuffer;    // 0x00  the open block, from MainHeap
    char *mCursor;    // 0x04  where the next text goes; 0 while no block is open
    int mBlockCount;  // 0x08  the capacity in 0x1000-byte steps
    u32 mCapacity;    // 0x0c
    u32 mLength;      // 0x10
    bool mDebug;      // 0x14  SubmitReflowBlock prints the block while it is set

    UIReflow();  // 0x27CA40
    ~UIReflow(); // 0x27CA60

    void ResetSize(const char *name, int height, int width);  // 0x27CAC8
    void ResetPosition(const char *name, int x, int y);       // 0x27CC10
    void ResetVisibility(const char *name, bool visible);     // 0x27CD58
    void ResetFontSizeOverride(const char *name, u32 size);   // 0x27CE50
    void ResetSwfAnimation(const char *name, const char *animation); // 0x27CF40
    void ResetSwfFileName(const char *name, const char *file);       // 0x27D018
    void AddToBlock(const char *text); // inline on PS2
    void ReallocateBlock();            // 0x27D0F8
    void OpenReflowBlock();            // 0x27D850
    void SubmitReflowBlock();          // 0x27D910
    void Reflow_Id(const char *name);  // 0x27DA00
    void Debug_PrintBlock(char *block); // 0x27E720
    void Tween_X(int x);     // 0x27D268
    void Tween_Y(int y);     // 0x27D3D8
    void Tween_H(u32 h);     // 0x27D550
    void Tween_W(u32 w);     // 0x27D6C0
    void Reflow_X(int x);    // 0x27DB58
    void Reflow_Y(int y);    // 0x27DCC8
    void Reflow_H(u32 h);    // 0x27DE40
    void Reflow_W(u32 w);    // 0x27DFB0
    // A tween of the named object over a duration, with a callback name for Flash.
    void OpenTweenBlock(const char *name, u32 duration, u32 delay, const char *callback); // 0x275C98
    void Tween_Alpha(u32 alpha);                          // 0x276218
    // Wii: Reflow_Alpha, on both builds a call of Tween_Alpha.
    void Reflow_Alpha(u32 alpha);                         // 0x27E2A0
    void Tween_ColorOverride(u32 color);                  // 0x2763A0
    void Tween_ColorOnlyOverride(u32 color);              // 0x276588
    void Reflow_Visibility(bool visible);                 // 0x276758
    void Reflow_Rotation(float rotation);                 // 0x27E130
    void Reflow_Action(const char *action);               // 0x27E2C0
    void Reflow_ColorOverride(u32 color);                 // 0x27E418
    void Reflow_ColorOnlyOverride(u32 color);             // 0x27E438
    void Reflow_FontSizeOverride(u32 size);               // 0x27E458
    void Reflow_SwfAnimation(const char *animation);      // 0x27E5C8
    void SubmitTweenBlock();                              // 0x27D190
};

#endif
