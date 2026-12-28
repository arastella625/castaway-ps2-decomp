#ifndef GAME_UI_TARGETS_S2C_CRDTARGET_H
#define GAME_UI_TARGETS_S2C_CRDTARGET_H

#pragma interface

#include "common/types.h"
#include "engine/graphics/ETextureDef.h"
#include "game/statemachine/UIObjectBase.h"

class ETexture;
class ERenderSurface;
class EShader;
class ERC;
class EWindow;

// Wii: CRDTarget, the credits screen in s2c ("CRD"). PS2 vtable 0x4CE4E0: the destructor
// (0x2985B8) stores it at +0x84, and its slots after the destructor hold the strcmp chains on
// "CRD_" names. The Wii's byte flags are 4-byte bools here. Names ours.
class CRDTarget : public UIObjectBase {
public:
    bool mExists;      // 0x88  set when Flash asks "CRD_exists"; Update does nothing before
    bool mShown;       // 0x8c  Wii 0xA5
    bool mTweening;    // 0x90  Wii 0xA6
    bool field_0x94;   // 0x94  Wii 0xA7, set by ShowCredits
    int mPhotoFrame;   // 0x98  Wii 0xA8: frames since ShowPhoto; Update slides the photo over 3600
    bool mPhotoShown;  // 0x9c  Wii 0xAC: Update toggles it when cheat 4 changes
    bool mEnded;       // 0xa0  Wii 0xB0, set by EndCredits
    int mState;        // 0xa4  Wii 0xB4: 0 before the scroll, 1 scrolling (StartCredits)
    f32 mStartTime;    // 0xa8  Wii 0xB8, _sysclock's seconds at StartCredits
    f32 field_0xac;    // 0xac  Wii 0xBC, 0.4
    f32 field_0xb0;    // 0xb0  Wii 0xC0, 1.0
    int field_0xb4;    // 0xb4  Wii 0xC4
    f32 field_0xb8;    // 0xb8  Wii 0xC8
    char *mText;       // 0xbc  Wii 0xCC, freed by EndCredits
    u32 pad_0xc0;
    bool mCheat;       // 0xc4  Wii 0xD4: player cheat 4 was on at ShowCredits
    ERenderSurface *mSurface; // 0xc8  Wii 0xD8
    EWindow *mWindow;         // 0xcc  Wii 0xDC
    int field_0xd0;           // 0xd0  Wii 0xE0
    ETextureDef mTextureDef;  // 0xd4  Wii 0xE4
    ETexture *mTexture; // 0xf4  Wii 0x104
    EShader *mShader;   // 0xf8  Wii 0x108
    UIObjectBase *mOwner; // 0xfc  Wii 0x10C, told "CRD_Completed" when the screen has faded out
    u32 mFilter;        // 0x100  the button filter the destructor pops. Name ours.

    CRDTarget(UIObjectBase *owner);                                // 0x297DE0

    virtual ~CRDTarget();                                          // 0x2985B8
    virtual void SetVariable(const char *name, const char *value); // 0x2B9DF0
    virtual int GetVariable(const char *name);                     // 0x2B9ED0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2B9FB0, a u16 *
    virtual void Update();                                         // 0x2BA038
    virtual void Draw(ERC *rc);                                    // 0x2BA030, empty

    // Wii's name: draws the text for the movie's "CRD_credits_box".
    void ScrollingCallback(ERC *rc, const structDrawCBparams *params); // 0x298768
    void ShowCredits();     // 0x2BA170
    void HideCredits();     // 0x2BA290
    void StartCredits();    // 0x2BA318
    void EndCredits();      // 0x2BA388
    void ShowPhoto();       // 0x2BA448
    void HidePhoto() const; // 0x2BA4B8
};

#endif
