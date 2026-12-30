#ifndef GAME_STATEMACHINE_EGAMESTATE_H
#define GAME_STATEMACHINE_EGAMESTATE_H

#pragma interface

#include "base/core/EContainerStream.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/types.h"

class ERC;
class EGameStateMan;

// Wii: EGameStateId. Its constructor, destructor and conversion are out of line there.
class EGameStateId {
public:
    u32 mID; // 0x00

    EGameStateId() : mID(0) {}
    EGameStateId(u32 id) : mID(id) {}
    EGameStateId(const EGameStateId &other) : mID(other.mID) {}
    operator u32() const { return mID; }
    EGameStateId &operator=(const EGameStateId &other)
    {
        mID = other.mID;
        return *this;
    }
};

// Wii: EGameState, the base of the engine-level game modes (DummyMode). PS2 vtable 0x4BF640:
// its destructor (0x26F880) stores it, and slots 1 to 4 are __pure_virtual (0x357458). The
// slot order is DummyMode's vtable (0x4BF2E8); EGameStateMan's Update and Draw call slots 2
// and 3 on both builds. The class has no base, so on PS2 the vptr follows its fields: 0x8,
// the offset InLevelBaseState::Draw loads it from. The Wii constructor sets an EGameStateId
// at +4.
class EGameState {
public:
    EGameStateId mState;     // 0x00  GetState
    EGameStateMan *mManager; // 0x04  AddState stores itself. Name ours
    // vptr                   0x08

    EGameState() { mState = EGameStateId(); }
    EGameStateId GetState() { return mState; } // Wii's name

    // Wii: __nw__10EGameStateFUl, inlined on PS2 (ESimsApp::Init).
    void *operator new(unsigned int size) { return MainHeap()->CallocWrapper(1, size, 0); }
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

// Wii: EGameStateMan, at _app+0x46C there. PS2 reaches it through the pointer at 0x511A34.
class EGameStateMan {
public:
    NLIteratorPtrType *mCurrent;      // 0x00
    TNodeList<EGameState *> mStates;  // 0x04
    EGameStateId mNextState;          // 0x10  Wii too; only the constructor's store is seen. Name ours

    // The name list called the first two TNodeList<EGameState *>'s constructor and DeleteAll.
    EGameStateMan();                   // 0x26F8C8
    ~EGameStateMan();                  // 0x26F8F0
    void AddState(EGameState *state);  // 0x26F938  Wii's name
    void SetState(EGameStateId state); // 0x264FE0, by GameData::GotoLiveMode
    void DeleteAllStates();            // 0x2650A0  Wii's name
    // Wii: KillState, inlined on PS2 (ELiveMode::QuitToMainMenu).
    void KillState()
    {
        if (mCurrent)
            SetState(EGameStateId(2));
    }
    inline void Update(); // InLevelBaseStateUpdate.cpp, the one place that inlines it
    // Inlined on PS2 (InLevelBaseState::Draw).
    void Draw(ERC *erc) { mStates.GetValue(mCurrent)->Draw(erc); }
};

extern EGameStateMan *g_pGameStateMan; // 0x511A34, name ours

#endif
