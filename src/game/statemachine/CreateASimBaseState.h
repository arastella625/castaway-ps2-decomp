#ifndef GAME_STATEMACHINE_CREATEASIMBASESTATE_H
#define GAME_STATEMACHINE_CREATEASIMBASESTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "weather/WeatherManager.h"

// Wii: CreateASimBaseState. PS2 vtable 0x4BF568; the slots it overrides are the virtuals declared here.
class CreateASimBaseState : public StateMachineFlow {
public:
    // Wii bytes 0x75 to 0x78, words on PS2; Reset sets the first to 1 and the rest to 0.
    int field_0x78;  // 0x78  Wii +0x75
    int field_0x7c;  // 0x7c  Wii +0x76
    int field_0x80;  // 0x80  Wii +0x77
    int field_0x84;  // 0x84  Wii +0x78

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    CreateASimBaseState(int id) : StateMachineFlow(id, 0x46434153)
    {
        field_0x78 = 0;
        field_0x7c = 0;
        field_0x80 = 0;
        field_0x84 = 0;
    }

    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);

    void OnBackOut(); // 0x264E88  Wii's name
    inline void GetDatasetName(char *name) const; // Wii's name, inlined on PS2

    // Wii's names, inlined on PS2 (InLevelCreateASimState::Update).
    bool CASAccepted() const { return !field_0x7c && field_0x80; }
    bool CASCanceled() const { return !field_0x7c && field_0x84; }

    // Reset's body. InLevelCreateASimState::Reset and PreGameCreateAFamilyState::Reset call
    // Reset on Wii and inline it on PS2, so the out-of-line Reset calls this twin.
    // Wii calls StateMachineState::Reset (empty) after the second marker; PS2 has no call.
    void ResetInline()
    {
        _globals.TraceStallTimer("CreateASimBaseState::Reset 1");
        GetWeatherManager()->Suspend();
        _globals.TraceStallTimer("CreateASimBaseState::Reset 2");
        field_0x80 = 0;
        field_0x84 = 0;
        OwnerResetReturnVal();
        field_0x7c = 0;
        field_0x78 = 1;
        SetStage(0);
        _gd.StageInitTiming(0, 8);
    }
};

#endif
