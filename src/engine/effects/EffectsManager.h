#ifndef ENGINE_EFFECTS_EFFECTSMANAGER_H
#define ENGINE_EFFECTS_EFFECTSMANAGER_H

#pragma interface

#include "common/EVec4.h"
#include "common/types.h"
#include "base/core/EContainerStream.h"
#include "common/EVec3.h"
#include "base/core/engine/dependencies/EAHeap.h"

class ERC;
struct EVec3;
class REffectsEmitter;
class ERTexture;
class FastAllocPool;
struct EffectsEmitterData;

namespace Effects {

class Effect;
class EffectsManager;
class EffectsSequencer;
class FastParticleEmitter;

// Wii: Effects::EffectsVisitor, what ForEachActiveEffect shows each effect to. Slots from the
// Wii's vtable; PS2's FastParticleEmitter::Accept calls the third (+0x18).
class EffectsVisitor {
public:
    virtual ~EffectsVisitor() {}
    virtual bool Visit(Effect &effect) = 0;
    virtual bool Visit(FastParticleEmitter &emitter) = 0;
    virtual bool Visit(EffectsSequencer &sequencer) = 0;
};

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
    EMat4 mLocal;         // 0x50  FastParticleEmitter turns this one (RotateEmitter). Name ours.
    EMat4 mCombined;      // 0x90  mLocal by mWorld (ComputeCombinedMatrix). Name ours.
    EVec4 mScale;         // 0xD0  all ones. Name ours
    EVec3 mStart;         // 0xE0  where mCombined was when bit 16 of the state was set. Name ours
    f32 field_0xec;       // 0xEC
    EVec4 mPosition;      // 0xF0  mCombined's last row. Name ours
    EMat4 mWorld;         // 0x100  the parent's transform (SetParentTransform). Name ours.
    // 0xD04 from DefaultInit; with bit 2 set SetParentTransform keeps the parent's rotation.
    // Name ours.
    int mFlags;           // 0x140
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

    virtual ~Effect();                     // 0x3E7CB0  inlined in FastParticleEmitter's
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

    EVec3 mAmbientColor;       // 0x00
    int mInitialized;          // 0x0C  a byte on the Wii; stored as a word here
    EntryList mEffects;        // 0x10
    EntryList mPendingDeletes; // 0x1C  Wii's Update deletes these

    EffectsManager() : mInitialized(0) {}

    static EffectsManager *s_pSingleton;   // 0x49FE04  Wii name
    static EffectsManager *GetSingleton(); // 0x3E6F58
    void SetAmbientColor(const EVec3 &color) { mAmbientColor = color; } // Wii's name; inlined on PS2
    void Update(f32 time);                 // 0x3E48B0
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

// Wii: FastParticleState, how a particle starts; the vector unit works out where it is from this and
// its age. Fields ours.
struct FastParticleState {
    EVec3 mPosition; // 0x00  the low 12 bits of x are how far through its cycle it is
    f32 mAngle;      // 0x0C  1024 for a free one when the emitter's bit 12 is set
    EVec3 mVelocity; // 0x10
    f32 mSpin;       // 0x1C

    u32 &CycleStart() { return *(u32 *)&mPosition.x; } // name ours
};

// Wii: FastParticlePacket, 16 particles in one block of gFastParticlePacketsPool. Fields ours.
struct FastParticlePacket {

    // The VIF commands around the data, from InitParticlePackets. Names ours.
    u32 mUnpackHeader;       // 0x000
    u16 mRange;              // 0x004  the particles alive: the first, and past the last above it
    u16 mSecondRange;        // 0x006  a second stretch, when the ring's ends meet in this packet
    u32 mCycle;              // 0x008
    f32 mAges[16];           // 0x00C
    f32 mSizes[16];          // 0x04C
    f32 field_0x8c[16];      // 0x08C
    u32 mUnpackParticles;    // 0x0CC
    FastParticleState mParticles[16]; // 0x0D0
    u32 mUnpackExtra;        // 0x2D0
    u16 mColors[16];         // 0x2D4  5 bits each of red, green and blue, and one of alpha
    u32 mStartProgram;       // 0x2F4
    u32 mNop[2];             // 0x2F8
};

// Wii: FastParticleEmitter, the one kind of effect; vtable 0x4FF8A8. CreateEffect allocates
// 0x1B0 bytes. Fields from the constructors; the Wii's are at PS2's - 4. Names ours.
class FastParticleEmitter : public Effect {
public:
    u32 mState;       // 0x150  bits 2 and 11 once it has stopped
    f32 field_0x154;  // 0x154
    f32 field_0x158;  // 0x158
    f32 field_0x15c;  // 0x15C
    f32 mAge;         // 0x160
    int field_0x164;  // 0x164  Stop puts the particle limit here
    int field_0x168;  // 0x168
    s16 mPacketCount;     // 0x16C
    s16 mParticleCapacity; // 0x16E  16 for each packet
    f32 field_0x170;  // 0x170
    f32 field_0x174;  // 0x174
    f32 mRotationA;   // 0x178
    f32 mRotationB;   // 0x17C
    f32 field_0x180;  // 0x180
    f32 mBurstScale;  // 0x184
    f32 field_0x188;  // 0x188
    f32 field_0x18c;  // 0x18C
    EffectsEmitterData *mData; // 0x190  mEmitter's, or its own when there is no mEmitter
    void *mBlock;     // 0x194  the same
    ERTexture *mTexture; // 0x198
    u16 field_0x19c;  // 0x19C
    u16 field_0x19e;  // 0x19E
    FastParticlePacket **mPackets; // 0x1A0
    REffectsEmitter *mEmitter;     // 0x1A4
    f32 field_0x1a8;  // 0x1A8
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

    void ComputeCombinedMatrix();              // 0x3E5AC8
    bool SharedInitPart2();                    // 0x3E4A18
    f32 UpdateBurst(int particles, f32 time, int *made, EVec3 &scale); // 0x3E4D98
    // 0x3E62A0  Wii's name
    void ComputeDispersionPositionAndVelocity(FastParticleState *particle, f32 fraction, f32 step, f32 time);
    int AddBurst(int count, f32 time, EVec3 &scale); // 0x3E4F78, Wii's name
    void FreeParticlePackets();                // 0x3E75C0
    inline void FreeParticlePacketsInline();
    bool PreRollParticles();                   // 0x3E7670
    bool AllocateParticlePackets(int count);   // 0x3E7880
    void RotateEmitter(f32 dt);                // 0x3E7A08
    static void InitParticlePool();            // 0x3E7AA8
    f32 DieOnLastFrame_Lifetime(FastParticlePacket *packet, u32 index); // 0x3E7B78
    void DoSimulationAndRender(ERC *rc);       // 0x3E8850

    static void operator delete(void *block) { MainHeap()->Free(block); }
};

// The start of the emitter's drawing packet, and the commands around each packet of particles.
// Names ours.
void InitDrawPacket(void *packet, u32 flags);              // 0x3E9ED0
void InitParticlePackets(FastParticleEmitter *emitter);    // 0x3E9F48

void InitEffectsMath(); // 0x3E93D8  Wii name
// Where the vector unit's two input buffers start and how far apart they are, as DoSimulationAndRender
// tells the VIF (BASE and OFFSET). Names ours.
void InitVifBuffers();      // 0x3E9EB0
extern int gVifBase;     // 0x49FE20
extern int gVifOffset;     // 0x49FE24
extern int gFlushArgument; // 0x49FE28  1; what it asks FlushChanges for is not known. Name ours
void Mat4SetEulerAngles34(f32 a, f32 b, f32 c, EMat4 &out); // 0x3E7CE0  Wii name

// Wii's name: the matrix that turns the new particles of an emitter that doesn't move with them. A lone
// pointer there; here it has 0x40 bytes of the large data and is read again after every store of a
// float, as an array's element is. Only the first is used.
extern EMat4 *gpCurrentMatrix1Ptr[];            // 0x57B500
extern FastAllocPool *gFastParticlePacketsPool; // 0x49FE0C  Wii names, these three
extern int gsNumberFastParticlePacketsInPool;   // 0x49FE10
extern void *gFastParticlePoolBuffer;           // 0x57B2F0

// Both are false when there was nothing to do.
bool InitializeEffectsSystem();  // 0x3E6EC8
bool ShutdownEffectsSystem();    // 0x3E6F18
void PreComputeRand32Table();    // 0x3E92B8
void SetSeed2(int seed);         // 0x3E9338

// Wii names. The generator that fills the table below: 20 numbers, an index that counts down
// through them, and the seed.
extern u32 gRandTable2[]; // 0x57B540
extern int gRandIndexk2;  // 0x57B590
extern int gRand;         // 0x49FE14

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

void SinCosf(f32 angle, f32 &sine, f32 &cosine); // 0x3E93E0  Wii's name

// Wii keeps Rand2 and Rand2f as functions; PS2 inlines them (WeatherManager::GetDamageEvents).
// The index is stored wrapped and then stepped; the compiler drops the first store in some copies.
inline u32 Rand2()
{
    gPrecomputedTableIndex &= kPreComputedTableSize - 1;
    return gPrecomputedRand32Table[gPrecomputedTableIndex++];
}

// 0 to 1: the bits as a float's mantissa between 1 and 2, less 1. The game masks
// with sll 9, srl 9 and subtracts 1.0 from the same 0x3F800000 it ORs in. Every copy uses $t0
// and $f4 for that constant whatever is free around it, so this part was assembly. It
// masks the caller's register without saying so, and who turns the bits for a second number after it
// gets the masked ones. Name ours.
inline f32 BitsToFloat(u32 bits)
{
    f32 value;
    asm volatile("sll %1,%1,9\n\t"
        "srl %1,%1,9\n\t"
        "lui $8,0x3F80\n\t"
        "or %1,%1,$8\n\t"
        "mtc1 %1,%0\n\t"
        "mtc1 $8,$f4\n\t"
        "sub.s %0,%0,$f4"
        : "=f"(value)
        : "r"(bits)
        : "$8", "$f4");
    return value;
}

inline f32 Rand2f()
{
    return BitsToFloat(Rand2());
}

} // namespace Effects

#endif
