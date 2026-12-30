#ifndef GAME_STATEMACHINE_THESIMSSTARTSCREENSTATEMACHINE_H
#define GAME_STATEMACHINE_THESIMSSTARTSCREENSTATEMACHINE_H

#pragma interface

#include "engine/graphics/EWindow.h"
#include "game/statemachine/StateMachine.h"
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "engine/graphics/ERFont.h"

// Wii: StartScreenVars, the start screen's timers; the global s_pVars points to the one
// instance. PS2 inlines Update into the machine's Update.
class StartScreenVars {
public:
    // Wii's constructor builds the EVec2 and calls Startup; PS2 inlines it.
    StartScreenVars() { Startup(); }
    // Makes the window and sets its clip from the screen height (a float division).
    void Startup(); // 0x270D00

    f32 mTime;           // 0x00
    f32 field_0x4;       // 0x04  Reset sets 15
    f32 mBlinkTime;      // 0x08
    bool mBlinkOn;       // 0x0c  Wii byte; flips every 0.43 seconds
    EVec2 field_0x10;    // 0x10  Reset sets (0.5, 0.805)
    f32 field_0x18;      // 0x18  Reset sets 0.6
    f32 field_0x1c;      // 0x1c
    EWindow *mWindow;    // 0x20  Wii: Startup makes it, Shutdown deletes it
    int field_0x24;      // 0x24  Wii +0x24, a byte
    int field_0x28;      // 0x28  Wii +0x25, a byte
    int field_0x2c;      // 0x2c  Wii +0x26, a byte; StartScreenStartState::Startup sets it
    int field_0x30;      // 0x30  Wii +0x27, a byte
    f32 field_0x34;      // 0x34  Wii +0x28; Startup fades the copyright in while it is 0

    void Update(float seconds)
    {
        mBlinkTime += seconds;
        mTime += seconds;
        if (mBlinkTime >= 0.43f) {
            // In this order the scheduler stores the time first, as the game does.
            mBlinkOn = !mBlinkOn;
            mBlinkTime -= 0.43f;
        }
    }
    // Inlined on PS2 (TheSimsStartScreenStateMachine::Reset). Wii constants.
    void Reset()
    {
        mTime = 0.0f;
        field_0x4 = 15.0f;
        mBlinkTime = 0.0f;
        mBlinkOn = true;
        field_0x10 = EVec2(0.5f, 0.805f);
        field_0x1c = 0.0f;
        field_0x18 = 0.6f;
        field_0x24 = 0;
        field_0x28 = 0;
        field_0x2c = 0;
        field_0x30 = 0;
        field_0x34 = 0.0f;
    }
    // Inlined on PS2 (StartScreenStartState::Draw).
    void DrawPressStart(ERC *erc) const
    {
        ERFont *font = _globals.mFont;
        if (mBlinkOn) {
            font->SetSize(25.0f, 1.0f, true);
            font->Select(erc);
            font->SetColor(s_press_start_color);
            font->DrawDs(erc, _globals.GetNewUIString("press_start_ps2", 0), s_press_start_position,
                         (EFontAlignX)2, (EFontAlignY)0, 0, 2.0f, 1.0f, true);
        }
    }
    static EVec4 s_press_start_color;    // 0x511300
    static EVec2 s_press_start_position; // 0x511310
    // Inlined on PS2 (TheSimsStartScreenStateMachine::Shutdown).
    void Shutdown()
    {
        delete mWindow;
        mWindow = 0;
    }
};

extern StartScreenVars *s_pVars; // 0x511318

// Wii: TheSimsStartScreenStateMachine. PS2 vtable 0x4BEC30.
class TheSimsStartScreenStateMachine : public StateMachine {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsStartScreenStateMachine(int id, int machineId) : StateMachine(id, machineId) {}

    virtual ~TheSimsStartScreenStateMachine();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
