#ifndef GAME_UI_CORE_UIBUTTONIMAGES_H
#define GAME_UI_CORE_UIBUTTONIMAGES_H

#pragma interface

#include "common/types.h"

class EResource;

// Wii: UIButtonImages, the controller button pictures that go inside text, a singleton. 35 of
// them; 0x1B0 bytes on both builds (Startup allocates it), with the PS2 vptr last. Field names
// ours.
class UIButtonImages {
public:
    u32 mShaderIds[35];       // 0x000  filled by DefineIDs
    EResource *mShaders[35];  // 0x08c  looked up on first use
    f32 mMinSizes[35];        // 0x118  28, or 48 for the wide pictures 5, 8 and 13
    int mReferenced;          // 0x1a4  Wii a byte: AddRefAll has run
    int mPlatform;            // 0x1a8  which set of ids DefineIDs takes: 0 on PS2, 3 on Wii
    // vptr                      0x1ac

    UIButtonImages();          // 0x27FC58
    virtual ~UIButtonImages();
    void DefineIDs();          // 0x278530
    static void LocalizeXBoxImages(); // 0x2788B8, Wii's name
    static void LocalizePS2Images();  // 0x278AE0, not on the Wii; name ours
    void AddRefAll();          // 0x27FCE8
    void DelRefAll();          // 0x27FD58
    static void Startup();     // 0x27FBB0
    static inline void StartupInline(); // the two Localize functions' copy
    static void Shutdown();    // 0x27FC00
    static EResource *GetButtonShader(int button); // 0x27FDC8
    static f32 GetButtonMinSize(int button);       // 0x27FE40

    static UIButtonImages *instance; // 0x492F38
};

#endif
