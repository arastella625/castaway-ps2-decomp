#ifndef GAME_LEVEL_SEQUENCEMANAGER_H
#define GAME_LEVEL_SEQUENCEMANAGER_H

#include "common/types.h"
#include "game/cas/Fader.h"
#include "game/SimCache.h"

// Wii: SequenceManager, which plays the scripted sequences (the end credits among them) with
// their background models. One instance, made on first use: GetSingleton allocates 0x4B8
// bytes (the Wii 0x4A4). The fields are from StartSequence and EndCredits, which match the
// Wii's order of work; the Wii puts a Fader at +0x10 and a CachedSimRenderManager at +0x20.
class SequenceManager {
public:
    // Wii: SequenceManager::eSequenceType; 2 also loads the catamaran model.
    typedef int eSequenceType;

    eSequenceType mSequenceType; // 0x00  StartSequence does nothing unless it is 0
    f32 field_0x4;               // 0x04  StartSequence clears it
    int field_0x8;               // 0x08  StartSequence clears it
    int field_0xc;               // 0x0c  StartSequence clears it
    Fader mFader;                // 0x10  Wii +0x10; StartSequence activates it
    CachedSimRenderManager mRenderManager; // 0x20  Wii +0x20
    u8 pad_0x21[0x214 - 0x21];
    int mBackgroundCache;        // 0x214 Wii +0x228: which of two background caches is current
    u8 pad_0x218[0x4ac - 0x218];
    u32 mButtonFilter;           // 0x4ac Wii +0x49C; the controller filter the sequence holds
    u8 pad_0x4b0[0x8];

    SequenceManager();             // 0x18E018
    static SequenceManager *GetSingleton();
    void StartSequence(eSequenceType type);
    void EndCredits();
    // Called by StartSequence at the Wii's places for these names.
    void LoadBackgroundModel(u32 a);   // 0x18F440
    void LoadCatamaranModel();         // 0x18F930
    void ReleaseAllBackgroundModels(); // 0x198008
    void LoadAllCommonModels();        // 0x198638
    void SwapBackgroundCache();

    static SequenceManager *s_pSequenceManager; // 0x4922A0
};

#endif
