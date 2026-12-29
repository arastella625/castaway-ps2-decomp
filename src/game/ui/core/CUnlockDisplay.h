#ifndef GAME_UI_CORE_CUNLOCKDISPLAY_H
#define GAME_UI_CORE_CUNLOCKDISPLAY_H

#pragma interface

#include "common/types.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3.h"
#include "engine/graphics/ELights.h"

// Wii: CUnlockDisplay, one 3D model in the UI (UI3D owns them). Only what UI3D uses; the vptr's
// place is from its deletes.
// Wii: CUnlockDisplayObject, one model of a display, in a list.
class CUnlockDisplayObject {
public:
    CUnlockDisplayObject *mNext; // 0x00

    void SetMultiColorIndex(int index); // 0x34FE50
};

// What SetupForObject shows: three resource ids and a word UI3D leaves 0. The Wii passes an
// ObjectDefinition, which the PS2's caller never has. Name ours.
struct UnlockDisplayObjects {
    u32 mIds[3]; // 0x0
    u32 mFlags;  // 0xc
};

class CUnlockDisplay {
public:
    u8 pad_0x0[0x350];
    ELights mLights;                       // 0x350  SetAmbientLight, SetDirectLight
    u8 pad_0x448[0x1c];
    class CUnlockDisplayObject *mObjects;  // 0x464  a list through each object's first word
    f32 mBoxLeft;                          // 0x468  SetDisplayBox; names ours
    void Draw(class ERC *rc); // 0x33D298, Wii's name
    f32 mBoxTop;                           // 0x46c
    f32 mBoxRight;                         // 0x470
    f32 mBoxBottom;                        // 0x474
    u8 pad_0x478[0x24];
    EVec3 mCameraPos;                      // 0x49c  ManualCameraPos
    int mDirectLightFlag[4];               // 0x4a8  SetDirectLightDir's bool, by light
    EVec3 mDirectLightDir[4];              // 0x4b8  SetDirectLightDir, normalised
    // vptr 0x4e8

    CUnlockDisplay(); // 0x33CAF8
    virtual ~CUnlockDisplay();
    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void SetupForObject(const UnlockDisplayObjects *objects, const EVec3 &a, const EVec3 &b,
                        const EVec3 &c); // 0x33CEC0
    void Update(); // 0x33D0E0
    // Wii's names.
    void SetDisplayBox(f32 left, f32 top, f32 right, f32 bottom); // 0x34F8A8
    void ManualCameraPos(f32 x, f32 y, f32 z);                     // 0x34F918
    void SetDirectLight(f32 r, f32 g, f32 b, int light);          // 0x34F928
    void SetAmbientLight(f32 r, f32 g, f32 b);                    // 0x34F980
    void SetMultiColorNumber(int number);                         // 0x34F9B8
} __attribute__((aligned(16))); // 0x4f0 bytes (UI3D::AddEntry)

#endif
