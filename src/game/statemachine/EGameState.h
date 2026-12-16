#ifndef GAME_STATEMACHINE_EGAMESTATE_H
#define GAME_STATEMACHINE_EGAMESTATE_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/types.h"

class ERC;

// Wii: EGameState, the base of the engine-level game modes (DummyMode). PS2 vtable 0x4BF640:
// its destructor (0x26F880) stores it, and slots 1 to 4 are __pure_virtual (0x357458). The
// slot order is DummyMode's vtable (0x4BF2E8); EGameStateMan's Update and Draw call slots 2
// and 3 on both builds. The class has no base, so on PS2 the vptr follows its fields: 0x8,
// the offset InLevelBaseState::Draw loads it from. The Wii constructor sets an EGameStateId
// at +4.
class EGameState {
public:
    u32 pad_0x0[2];
    // vptr                   0x08

    // Wii: __dl__10EGameStateFPv, MainHeap()->Free(p). Inlined into both destructors on PS2.
    void operator delete(void *p) { MainHeap()->Free(p); }

    // Inline: DummyMode's destructor stores this vtable with no call.
    virtual ~EGameState() {}
    virtual void Init(int a) = 0;
    virtual void Update() = 0;
    virtual void Draw(ERC *erc) = 0;
    virtual void Reset(int a) = 0;
    virtual void PauseAllSounds();
};

// Wii: TNodeList<EGameState *>'s node; GetData returns the state.
struct EGameStateNode {
    EGameState *mData; // 0x00
};

// Wii: EGameStateId. Its constructor and destructor are out of line there.
class EGameStateId {
public:
    u32 mID; // 0x00

    EGameStateId(u32 id) : mID(id) {}
    EGameStateId(const EGameStateId &other) : mID(other.mID) {}
};

// Wii: EGameStateMan, at _app+0x46C there. PS2 reaches it through the pointer at 0x511A34.
class EGameStateMan {
public:
    EGameStateNode *mCurrent; // 0x00  Wii: the TNodeList's current node

    void SetState(EGameStateId state); // 0x264FE0, by GameData::GotoLiveMode
    // Inlined on PS2 (InLevelBaseState::Draw).
    void Draw(ERC *erc) { mCurrent->mData->Draw(erc); }
};

extern EGameStateMan *g_pGameStateMan; // 0x511A34, name ours

#endif
