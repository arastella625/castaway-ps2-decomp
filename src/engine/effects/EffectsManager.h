#ifndef ENGINE_EFFECTS_EFFECTSMANAGER_H
#define ENGINE_EFFECTS_EFFECTSMANAGER_H

#include "common/types.h"
#include "base/core/EContainerStream.h"

class ERC;
struct EVec3;
class REffectsEmitter;

namespace Effects {

class EffectsVisitor;
class EffectsManager;

// Wii: Effects::Effect, the base of what EffectsManager runs. Its vtable has the destructor and
// four pure slots, named from FastParticleEmitter's (Wii). PS2 keeps the vptr at 0x144:
// EffectsManager deletes through slot 0 there and ForEachEffectInList calls Accept (+0x2C).
class Effect {
public:
    // Wii: Effect::ClientParams, what CreateEffect passes to the emitter's constructor.
    struct ClientParams;

    u8 pad_0x0[0x144];
    // vptr 0x144

    virtual ~Effect();
    virtual void Update(f32 dt, EVec3 &position) = 0;
    virtual void Render(ERC *rc) = 0;
    virtual void Stop() = 0;
    virtual bool Accept(EffectsVisitor &visitor) = 0;
};

// Wii: Effects::EffectsManager, the list of running effects and of those to delete. The single
// instance is made on first use and never freed.
class EffectsManager {
public:
    // Wii: EffectsManager::EffectEntry. AddEffect makes one for each effect.
    struct EffectEntry {
        u32 field_0x0;   // 0x0  0 from AddEffect; not read here
        int mScheduled;  // 0x4  on the deletion list. Name ours.
        Effect *mEffect; // 0x8

        EffectEntry(Effect *effect) : field_0x0(0), mScheduled(0), mEffect(effect) {}
    };
    typedef TNodeList<EffectEntry *> EntryList;

    u8 pad_0x0[0xC];
    int mInitialized;          // 0x0C  a byte on the Wii; stored as a word here
    EntryList mEffects;        // 0x10
    EntryList mPendingDeletes; // 0x1C  Wii's Update deletes these

    EffectsManager() : mInitialized(0) {}

    static EffectsManager *s_pSingleton;   // 0x49FE04  Wii name
    static EffectsManager *GetSingleton(); // 0x3E6F58
    bool Initialize();                     // 0x3E6FC0
    bool Shutdown();                       // 0x3E6FE0
    bool DeleteAll();                      // 0x3E6FE8
    Effect *CreateEffect(REffectsEmitter &emitter, Effect::ClientParams *params); // 0x3E7060
    bool DeleteEffect(Effect &effect);                                            // 0x3E7158
    void ScheduleEffectForDeletion(EffectEntry *entry);                           // 0x3E71D8
    bool AddEffect(Effect *effect);                                               // 0x3E7208
    bool AddEntryToList(EffectEntry *entry, EntryList &list);                     // 0x3E7298
    bool RemoveEntryFromList(EffectEntry *entry, EntryList &list, NLIteratorPtrType **position); // 0x3E72C8
    EffectEntry *FindEffectInList(Effect *effect, EntryList &list, NLIteratorPtrType **position); // 0x3E7320
    bool ForEachActiveEffect(EffectsVisitor &visitor);                    // 0x3E7360
    bool ForEachEffectInList(EffectsVisitor &visitor, EntryList &list);   // 0x3E7388
};

// Wii: FastParticleEmitter, the one kind of effect. Only what the manager calls.
class FastParticleEmitter : public Effect {
public:
    static void InitModule(); // 0x3E73F8
};

void InitEffectsMath(); // 0x3E93D8  Wii name

// Both are false when there was nothing to do.
bool InitializeEffectsSystem();  // 0x3E6EC8
bool ShutdownEffectsSystem();    // 0x3E6F18
void PreComputeRand32Table();    // 0x3E92B8
void SetSeed2(int seed);         // 0x3E9338

} // namespace Effects

#endif
