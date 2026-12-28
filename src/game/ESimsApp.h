#ifndef GAME_ESIMSAPP_H
#define GAME_ESIMSAPP_H

#pragma interface

#include "engine/core/EApp.h"

// Wii: ESimsApp, the game's application object (game/unity on Wii), an EApp. Only what is
// matched is declared.
class ESimsApp : public EApp {
public:
    virtual ~ESimsApp();
    virtual const char *GetBuildVersion(); // 0x343E08
    virtual const char *GetAppName();      // 0x343368, "The Sims Castaway"
    // Wii's name. Keeps a neighbourhood file name ending in .ngh, and sets _globals+0x164 by
    // which island it is.
    void SetNghName(const char *name) const; // 0x343C38
    void SetStartLot(int lot) const;         // 0x343C28
    // Wii's names. Update is the frame; the four inline ones are functions there.
    void UpdateShaders(f32 seconds) const; // 0x2FE368
    void UpdateAudio() const;              // 0x2FE518
    void UpdateDraw();                     // 0x2FE6E0
    virtual void Update();                 // 0x2FEAB0
    void UpdateCheats() const;
    void UpdateApt() const;
    void UpdateGame() const;
    // Wii: GetStartLot, inlined on PS2 (NeighborhoodState::Update). The field is a static.
    int GetStartLot() const { return m_startLot; }

    // Wii: GetNghName, inlined on PS2 (GameData::LoadDefaultNeighborhood).
    const char *GetNghName() const { return m_nameOfNgh; }

    // 0x15c is what other code reads through g_pGameStateMan (0x511A34).
    u32 pad_0x15c[3];
    int field_0x168; // 0x168  MMUTarget's constructor sets it

    static int m_startLot;         // 0x49A6F8  name ours
    static char m_nameOfNgh[0x10]; // 0x5B7EC0
};

// Wii: _app, the one application object. Calls on it are direct.
extern ESimsApp _app; // 0x5118D8

#endif
