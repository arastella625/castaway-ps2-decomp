#ifndef GAME_ESIMSAPP_H
#define GAME_ESIMSAPP_H

#pragma interface

#include "engine/core/EApp.h"

// Wii: ESimsApp, the game's application object (game/unity on Wii), an EApp. Only what is
// matched is declared.
class ESimsApp : public EApp {
public:
    class EGameStateMan *mGameStateMan; // 0x15c  Wii +0x46C. Name ours
    u32 pad_0x160;
    class EWindow *mWindow;             // 0x164  Wii +0x474. Name ours

    virtual ~ESimsApp();
    virtual const char *GetBuildVersion(); // 0x343E08
    virtual const char *GetAppName();      // 0x343368, "The Sims Castaway"
    virtual void Shutdown();               // 0x343D30
    // Wii's name. Keeps a neighbourhood file name ending in .ngh, and sets _globals+0x164 by
    // which island it is.
    void SetNghName(const char *name) const; // 0x343C38
    void SetStartLot(int lot) const;         // 0x343C28
    // Wii: GetStartLot, inlined on PS2 (NeighborhoodState::Update). The field is a static.
    int GetStartLot() const { return m_startLot; }

    // Wii: GetNghName, inlined on PS2 (GameData::LoadDefaultNeighborhood).
    const char *GetNghName() const { return m_nameOfNgh; }

    static int m_startLot;         // 0x49A6F8  name ours
    static char m_nameOfNgh[0x10]; // 0x5B7EC0
};

// Wii: _app, the one application object. Calls on it are direct.
extern ESimsApp _app; // 0x5118D8

#endif
