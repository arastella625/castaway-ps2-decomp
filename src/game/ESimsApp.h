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
    virtual void Shutdown();               // 0x343D30
    // Wii's name. Keeps a neighbourhood file name ending in .ngh, and sets _globals+0x164 by
    // which island it is.
    void SetNghName(const char *name) const; // 0x343C38
    void SetNghNameInline(const char *name) const;
    void SetStartLot(int lot) const;         // 0x343C28
    void parseCommandLine();                 // 0x2FD210  Wii's name
    // Wii's names.
    void InitManagerArcOffsets1();           // 0x343E18
    void InitManagerArcOffsets2();           // 0x2FDA58
    void LoadSimulatorGlobs();               // 0x343ED8
    void initContinue();                     // 0x2FE0B0
    virtual void ShowInitialDisplay();       // 0x2FDD60
    virtual void Init();                     // 0x2FD4C8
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
    class EGameStateMan *mGameStateMan; // 0x15c  Wii +0x46C
    class ERC *mRC;  // 0x160  Wii +0x470: what the frame is drawn with. Names ours from here
    class EWindow *mWindow; // 0x164  Wii +0x474
    int field_0x168; // 0x168  MMUTarget's constructor sets it
    int mTakeScreenshot;   // 0x16c  Wii +0x479, a byte
    int mScreenshotTilesX; // 0x170  Wii +0x47C
    int mScreenshotTilesY; // 0x174  Wii +0x480

    static int m_startLot;         // 0x49A6F8  name ours
    static char m_nameOfNgh[0x10]; // 0x5B7EC0
};

// Wii: _app, the one application object. Calls on it are direct.
extern ESimsApp _app; // 0x5118D8

#endif
