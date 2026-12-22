#ifndef GAME_STATEMACHINE_ELIVEMODE_H
#define GAME_STATEMACHINE_ELIVEMODE_H

#pragma interface

#include "game/statemachine/EGameState.h"

class CameraDirector;

// Wii: ELiveMode, the game mode that runs a loaded lot. PS2 vtable 0x4BF020 (its destructor
// stores it); the slots are EGameState's, all overridden: ~ELiveMode 0x26FC10, Init 0x26FC70,
// Update 0x268F80, Draw 0x269398, Reset 0x267830, PauseAllSounds 0x2701B8. The one instance
// is GameData::mLoadInfo (Wii _gd + 0x70): the constructor sets it and the destructor clears it.
// Wii fields from 0xC; PS2's match them to 0x10, then the Wii's bytes are words.
class ELiveMode : public EGameState {
public:
    int field_0xc;   // 0x0c  Wii too; TriggerIntroCamera sets it, the constructor clears it
    int field_0x10;  // 0x10  Wii a float (the constructor's constant); GenericSimCall 9 clears it
    u32 pad_0x14[3]; // 0x14
    int field_0x20;  // 0x20  Wii +0x17, a byte; while set, cBoxX::Update leaves the ambient score alone
    u32 pad_0x24;    // 0x24
    int mDontDraw;   // 0x28  Wii +0x19, a byte; the constructor sets it

    // Wii: SetDontDraw, inlined on PS2 (ChangeHouseDemolishHouse::Update).
    void SetDontDraw(bool dontDraw) { mDontDraw = dontDraw; }

    virtual ~ELiveMode();
    virtual void Init(int a);           // 0x26FC70, not written yet
    virtual void Update();              // 0x268F80, not written yet
    virtual void Draw(ERC *erc);        // 0x269398, not written yet
    virtual void Reset(int a);          // 0x267830, not written yet
    virtual void PauseAllSounds();

    void TriggerIntroCamera(CameraDirector *camera);
    bool EndIntroCamera(CameraDirector *camera, class ESimsCam *cam) const; // 0x2701F0
};

#endif
