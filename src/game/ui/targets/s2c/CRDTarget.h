#ifndef GAME_UI_TARGETS_S2C_CRDTARGET_H
#define GAME_UI_TARGETS_S2C_CRDTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

class ETexture;
class ERenderSurface;
class EShader;

// Wii: CRDTarget, the credits screen in s2c ("CRD"). Its vtable is not found yet, so only the
// plain members matched are declared. The Wii's byte flags are 4-byte bools here. Names ours.
class CRDTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x4];
    bool mShown;       // 0x8c  Wii 0xA5
    bool mTweening;    // 0x90  Wii 0xA6
    bool field_0x94;   // 0x94  Wii 0xA7, set by ShowCredits
    int field_0x98;    // 0x98  Wii 0xA8, cleared by ShowPhoto
    bool field_0x9c;   // 0x9c  Wii 0xAC, cleared by ShowCredits
    bool mEnded;       // 0xa0  Wii 0xB0, set by EndCredits
    int mState;        // 0xa4  Wii 0xB4: 0 before the scroll, 1 scrolling (StartCredits)
    f32 mStartTime;    // 0xa8  Wii 0xB8, _sysclock's seconds at StartCredits
    u32 pad_0xac[4];
    char *mText;       // 0xbc  Wii 0xCC, freed by EndCredits
    u32 pad_0xc0;
    bool mCheat;       // 0xc4  Wii 0xD4: player cheat 4 was on at ShowCredits
    ERenderSurface *mSurface; // 0xc8  Wii 0xD8
    u32 pad_0xcc[10];
    ETexture *mTexture; // 0xf4  Wii 0x104
    EShader *mShader;   // 0xf8  Wii 0x108

    void ShowCredits();     // 0x2BA170
    void HideCredits();     // 0x2BA290
    void StartCredits();    // 0x2BA318
    void EndCredits();      // 0x2BA388
    void ShowPhoto();       // 0x2BA448
    void HidePhoto() const; // 0x2BA4B8
};

#endif
