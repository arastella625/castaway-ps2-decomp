#ifndef GAME_UI_TARGETS_S2C_O2TTARGET_H
#define GAME_UI_TARGETS_S2C_O2TTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/targets/tsc5/MSSTarget.h"

// Wii: O2TTarget, the options screen in s2c ("O2T"). PS2 vtable 0x4CE1D8: the destructor
// (0x2ACEB0) stores it at +0x84; Update and Draw are UIObjectBase's on PS2 (Wii overrides
// Update). No second base. From the filter on, the fields are Wii's less 0x34 (Wii's
// UIDialog is 0xA0 bytes, PS2's 0x94); PS2 has no WiiMoteToGridInteractor. Names ours.
class O2TTarget : public UIObjectBase {
public:
    bool mMovieExists;   // 0x88  set when the movie asks for "O2T_exists". Name ours.
    int mTab;            // 0x8c  the options tab: 0 audio, 1 music, 2 other
    int mPreviousTab;    // 0x90  the tab before SetTopLevelState
    bool field_0x94;     // 0x94  Wii 0xB0: ShowHelp does nothing while it is set
    // Cleared by the constructor; nothing matched so far reads them.
    int field_0x98;
    int field_0x9c;
    int field_0xa0;
    int field_0xa4;
    UIDialog field_0xa8;       // 0xa8   Wii 0xC4
    UIDialog field_0x13c;      // 0x13c  Wii 0x164
    u32 mFilter;               // 0x1d0  Wii 0x204, the button filter the destructor pops
    HelpDialog mHelpDialog;    // 0x1d4  Wii 0x208
    int field_0x274;
    bool field_0x278;          // 0x278  Wii 0x2B1: ShowHelp does nothing while it is set
    bool field_0x27c;          // 0x27c  Wii 0x2B2: OnSaveSettingsDialogClose clears it
    MSSTarget *field_0x280;    // 0x280  Wii 0x2B4, the music screen; deleted with this one
    bool field_0x284;          // 0x284  Wii 0x2B8: "O2T_Close_Screen" then deletes this at once

    // Wii: m_pSingletonPtr, cleared by the destructor.
    static O2TTarget *m_pSingletonPtr; // 0x499830
    // The options as they were when the screen opened, so Restore can undo the player's
    // changes. Wii's statics, in the Wii's order; the flags are words here (bytes on Wii).
    // Signed: RestoreAudioOptions passes them on with lb (Wii: extsb).
    static s8 m_CurrentSFXVolume;      // 0x499834
    static s8 m_CurrentMusicVolume;    // 0x499835
    static s8 m_CurrentAmbientVolume;  // 0x499836
    static s8 m_CurrentVoiceVolume;    // 0x499837
    static bool m_bRumbleOn;           // 0x499838
    static bool m_bCameraRotateDC;     // 0x49983C
    static bool m_bCameraRotate;       // 0x499840
    static bool m_bFreeWill;           // 0x499844
    static bool m_bFreeWillClassic;    // 0x499848
    static u8 m_DelayInitiateFreeWill; // 0x49984C

    O2TTarget(int flowRequest);                                    // 0x2AC000
    virtual ~O2TTarget();                                          // 0x2ACEB0
    virtual void SetVariable(const char *name, const char *value); // 0x2AD0F8
    virtual int GetVariable(const char *name);                     // 0x2AD6F8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2ADBF0, a u16 *

    void RememberAudioOptions();        // 0x2BEF88
    void RememberGameOptions();         // 0x2BEFC8
    // True when an option is no longer what it was when the tab opened.
    bool AudioOptionsModified();        // 0x2BED78
    bool GameOptionsModified();         // 0x2BEDE0
    // "O2T_SettingsSave": asks whether to save when the open tab has changes, or tells the movie
    // it is done.
    void OnStateChange();               // 0x2ADE88
    void SpawnSaveSettingsDialog();     // 0x2ADFC0
    // The three tab icons for the tab named by the second argument, the open one lit.
    void UpdateShaders(const char *a, const char *b); // 0x2AE2B0
    // Members, though none of the four reads this: their callers pass it in a0.
    void RestoreAudioOptions();         // 0x2AE210
    void RestoreGameOptions();          // 0x2BF020
    // The save-settings dialog's callback: 0 commits the music screen's choices, 1 undoes
    // the current tab's changes (audio or other); then "O2T_SettingsSaveDone".
    void OnSaveSettingsDialogClose(int button); // 0x2BEEF0
    // Flash commands; the first argument is the command's name.
    void StartScreenWizard(const char *a, const char *b); // 0x2BF2E0
    void ExitScreenWizard(const char *a, const char *b);  // 0x2BF370
    void ShowHelp();                                      // 0x2BF240
    void SetTopLevelState(const char *a, const char *b);  // 0x2BECF0
    void Shutdown(const char *a, const char *b);          // 0x2BED28
    void OnSaveGameComplete(bool a);                      // 0x2BF3B8
    static bool FlashScreenReady();                              // 0x2BF3F8
    // The picture's position is kept as -25 to 25; Local turns it into the movie's 0 to 1 and
    // Global turns it back.
    f32 GetScreenXLocal(s8 x);                            // 0x2BF090
    s8 GetScreenXGlobal(f32 x);                           // 0x2BF0F0
    f32 GetScreenYLocal(s8 y);                            // 0x2BF168
    s8 GetScreenYGlobal(f32 y);                           // 0x2BF1C8
};

#endif
