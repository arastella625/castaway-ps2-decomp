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
    f32 field_0x10;  // 0x10  Wii a float (the constructor's constant); GenericSimCall 9 clears it
    int field_0x14;  // 0x14  Wii +0x14 and +0x15, bytes; LiveModeInitState::Update sets one
    int field_0x18;  // 0x18  and clears the other
    int mGoingToNeighborhood; // 0x1c  Wii: SetGoingToNeighborhoodMode, a byte
    int field_0x20;  // 0x20  Wii +0x17, a byte; while set, cBoxX::Update leaves the ambient score alone
    int mInitialized; // 0x24  Wii +0x18, a byte: SetInitialized
    int mDontDraw;   // 0x28  Wii +0x19, a byte; the constructor sets it
    int field_0x2c;  // 0x2c  Wii +0x1A, a byte; Init clears it
    class EResource *mShader; // 0x30  Wii +0x1C; Init loads 0x9F93FF74. Name ours
    int mIntroLot;   // 0x34  Wii +0x20; StartIntroCamera: the current house less one. Name ours

    // Wii: SetDontDraw, inlined on PS2 (ChangeHouseDemolishHouse::Update).
    void SetDontDraw(bool dontDraw) { mDontDraw = dontDraw; }
    // Wii's names, inlined on PS2 (LiveModeInitState::Update).
    void SetGoingToNeighborhoodMode(bool going) { mGoingToNeighborhood = going; }
    void SetInitialized(bool initialized) { mInitialized = initialized; }
    int GetIntroCameraState() const { return field_0xc; }

    ELiveMode();                        // 0x26FBC0
    virtual ~ELiveMode();
    virtual void Init(int a);           // 0x26FC70
    virtual void Update();              // 0x268F80
    virtual void Draw(ERC *erc);        // 0x269398, not written yet
    virtual void Reset(int a);          // 0x267830
    virtual void PauseAllSounds();

    void TriggerIntroCamera(CameraDirector *camera);
    // Wii's names.
    void DrawMain(ERC *erc);  // 0x269878
    void QuitToMainMenu();    // 0x268898
    bool IsReadyForUpdate();  // 0x268970
    void UpdateIntroCamera(); // 0x268B68
    inline void GotoStartMode();
    inline void ChangeHouse() const;
    bool StartIntroCamera(CameraDirector *camera, class ESimsCam *cam); // 0x269B40
    bool EndIntroCamera(CameraDirector *camera, class ESimsCam *cam) const; // 0x2701F0
};

#endif
