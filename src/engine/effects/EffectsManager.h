#ifndef ENGINE_EFFECTS_EFFECTSMANAGER_H
#define ENGINE_EFFECTS_EFFECTSMANAGER_H

#include "common/types.h"
#include "base/core/EContainerStream.h"
#include "common/EVec3.h"
#include "base/core/engine/dependencies/EAHeap.h"

class ERC;
struct EVec3;
class REffectsEmitter;

namespace Effects {

class EffectsVisitor;
class EffectsManager;

// Wii: Effects::Effect, the base of what EffectsManager runs. Its vtable (PS2 0x4FF8E0) has the
// destructor (0x3E7CB0) and four pure slots, named from FastParticleEmitter's (Wii). PS2 keeps
// the vptr at 0x144: EffectsManager deletes through slot 0 there and ForEachEffectInList calls
// Accept (+0x2C). Wii offsets are PS2's + 8 (its vptr comes first).
class Effect {
public:
    // Wii: Effect::ClientParams, what CreateEffect passes to the emitter's constructor. The
    // Wii's two bytes at 0x48 are words here (PS2 bool is 4 bytes). Field names ours.
    struct ClientParams {
        EMat4 mTransform; // 0x00  the identity by default
        s16 field_0x40;   // 0x40  (Wii lha)
        int field_0x44;   // 0x44
        bool field_0x48;  // 0x48
        bool field_0x4c;  // 0x4C

        // Wii: __ct__Q37Effects6Effect12ClientParamsFv, out of line there; inlined on PS2. It
        // clears field_0x44 twice, the second time after Id.
        ClientParams()
        {
            field_0x40 = 0;
            field_0x44 = 0;
            field_0x48 = false;
            field_0x4c = false;
            mTransform.Id();
            field_0x44 = 0;
        }
        // The Effect constructor copies through this with a self test (Wii: cmplw, beq).
        ClientParams &operator=(const ClientParams &other)
        {
            if (this != &other) {
                field_0x40 = other.field_0x40;
                field_0x44 = other.field_0x44;
                field_0x48 = other.field_0x48;
                field_0x4c = other.field_0x4c;
                mTransform = other.mTransform;
            }
            return *this;
        }
    };

    ClientParams mParams; // 0x00
    u8 pad_0x50[0xB0];
    EMat4 mWorld;         // 0x100  the parent's transform (SetParentTransform). Name ours.
    // 0xD04 from DefaultInit; with bit 2 set SetParentTransform keeps the parent's rotation.
    // Name ours.
    u32 mFlags;           // 0x140
    // vptr 0x144

    // CreateEffect allocates 16-aligned from the main heap. Inline and throwing, so PS2 calls
    // the constructor without testing the block (the Wii tests it).
    static void *operator new(unsigned int size)
    {
        return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    }

    Effect();                              // 0x3E9128
    Effect(const ClientParams &params);    // 0x3E9178
    void DefaultInit();                    // 0x3E9218
    void SetParentTransform(const EMat4 &transform); // 0x3E9248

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

// Wii: FastParticleEmitter, the one kind of effect; vtable 0x4FF8A8. CreateEffect allocates
// 0x1B0 bytes. Fields from the constructors; the Wii's are at PS2's - 4. Names ours.
class FastParticleEmitter : public Effect {
public:
    u8 pad_0x150[0x1C];
    s16 field_0x16c;  // 0x16C
    u8 pad_0x16e[0x22];
    int field_0x190;  // 0x190
    int field_0x194;  // 0x194
    int field_0x198;  // 0x198
    s16 field_0x19c;  // 0x19C
    s16 field_0x19e;  // 0x19E
    int field_0x1a0;  // 0x1A0
    int field_0x1a4;  // 0x1A4
    int field_0x1a8;  // 0x1A8
    u8 pad_0x1ac[0x4];

    FastParticleEmitter();                              // 0x3E7420
    FastParticleEmitter(const Effect::ClientParams &params); // 0x3E7478

    virtual ~FastParticleEmitter();                     // 0x3E74D0
    virtual void Update(f32 dt, EVec3 &position);       // 0x3E5C88
    virtual void Render(ERC *rc);                       // 0x3E7C60
    virtual void Stop();                                // 0x3E7B38
    virtual bool Accept(EffectsVisitor &visitor);       // 0x3E7C80

    bool Init(REffectsEmitter &emitter); // 0x3E7970

    static void InitModule(); // 0x3E73F8
};

void InitEffectsMath(); // 0x3E93D8  Wii name

// Both are false when there was nothing to do.
bool InitializeEffectsSystem();  // 0x3E6EC8
bool ShutdownEffectsSystem();    // 0x3E6F18
void PreComputeRand32Table();    // 0x3E92B8
void SetSeed2(int seed);         // 0x3E9338

// Wii: a table of precomputed random numbers read in turn (game/animation on the Wii, which
// keeps it in namespace Effects with the rest). A namespace, not a class: the game's
// parameterless functions mangle as `__7Effectsv` (InitializeEffectsSystem, InitEffectsMath),
// which only a namespace function gives; a static member would be `__7Effects`. Data names
// (`_7Effects$gPrecomputedTableIndex`) are the same either way.
extern const int kPreComputedTableSize; // 0x4FF984, a power of two
extern u32 gPrecomputedTableIndex;      // 0x49FE18
extern u32 gPrecomputedRand32Table[];   // 0x57B300

union FloatBits {
    f32 f;
    u32 i;
};

// Wii keeps Rand2 and Rand2f as functions; PS2 inlines them (WeatherManager::GetDamageEvents).
inline u32 Rand2()
{
    u32 index = gPrecomputedTableIndex & (kPreComputedTableSize - 1);
    gPrecomputedTableIndex = index + 1;
    return gPrecomputedRand32Table[index];
}

// 0 to 1: the random bits as a float's mantissa between 1 and 2, less 1. The game masks
// with sll 9, srl 9 and subtracts 1.0 from the same 0x3F800000 it ORs in.
inline f32 Rand2f()
{
    FloatBits one;
    one.i = 0x3F800000;
    FloatBits value;
    value.i = ((Rand2() << 9) >> 9) | one.i;
    return value.f - one.f;
}

} // namespace Effects

#endif
