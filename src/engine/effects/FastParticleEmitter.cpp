#include "engine/effects/EffectsManager.h"
#include "engine/resource/REffectsEmitter.h"
#include "engine/manager/ETextureManager.h"
#include "base/core/FastAllocPool.h"

// Wii: FastParticleEmitter (engine/effects2). Its constructors are in EffectsManager.cpp.

namespace Effects {

// Effect.cpp has the out-of-line copy.
inline Effect::~Effect()
{
}

// The description and the block it came from are the resource's when there is one.
FastParticleEmitter::~FastParticleEmitter()
{
    if (mData && !mEmitter) {
        if (mData->mTextureID)
            _textureman.DelRef(mData->mTextureID, 1);
        MainHeap()->Free(mData);
        mData = 0;
    }
    FreeParticlePackets();
    if (mBlock && !mEmitter) {
        MainHeap()->Free(mBlock);
        mBlock = 0;
    }
    if (mEmitter)
        mEmitter->DelRef();
}

// SharedInitPart2 has this inline, the destructor calls it.
inline void FastParticleEmitter::FreeParticlePacketsInline()
{
    if (mPackets) {
        for (int i = 0; i < mPacketCount; i++)
            gFastParticlePacketsPool->Free(mPackets[i]);
        MainHeap()->Free(mPackets);
        mPackets = 0;
    }
    mPacketCount = 0;
    field_0x19c = 0;
    field_0x19e = 0;
}

void FastParticleEmitter::FreeParticlePackets()
{
    FreeParticlePacketsInline();
}

// Wii: runs the emitter ahead before its first frame. True when it stopped before the steps ran
// out.
bool FastParticleEmitter::PreRollParticles()
{
    EVec3 scale(1.0f, 1.0f, 1.0f);
    int zero = 0;
    int count;
    bool fixedStep = true;
    f32 step = 0.0f;
    f32 time = 0.0f;

    field_0x19e = 0;
    field_0x19c = 0;
    ComputeCombinedMatrix();
    if (mData->mDelay > 0.0f) {
        count = 0;
    } else if (field_0x180 <= 0.0f) {
        count = 1;
    } else if (mData->mLifetime <= 0.0f) {
        if (mData->mMaxParticles <= 0) {
            count = 0;
        } else {
            f32 random = Rand2f() * mData->mBurstRandom;
            int burst = (int)(mBurstScale * (mData->mBurstCount + random));
            count = (mData->mMaxParticles + burst - 1) / burst;
        }
    } else {
        time = mData->mLifetime;
        count = 1000;
        fixedStep = false;
    }
    for (; count > 0 && (mData->mLifetime <= 0.0f || time > 0.001f); count--) {
        step = UpdateBurst(field_0x19c, time, &zero, scale);
        field_0x15c = 0.0f;
        if (step <= 0.0f)
            break;
        if (!fixedStep)
            time -= step;
    }
    field_0x158 = 0.0f;
    field_0x15c = 0.0f;
    return count != 0;
}

// Wii: how long the next burst takes, at random around the emitter's rate, and how many particles
// it made. 0 when there is none.
f32 FastParticleEmitter::UpdateBurst(int particles, f32 time, int *made, EVec3 &scale)
{
    *made = 0;
    if (field_0x180 < 0.0f && (mState & 0x10)) {
    none:
        return 0.0f;
    }
    f32 step;
    if (mData->mFlags & 0x40000)
        step = field_0x180 * (mData->mRateRandom + Rand2f());
    else
        step = field_0x180;
    int count = (int)(mBurstScale * (mData->mBurstCount + Rand2f() * mData->mBurstRandom));
    int room = mData->mMaxAlive - particles;
    if (room < count)
        count = room;
    field_0x15c += step;
    if (!count || (mData->mMaxParticles >= 0 && field_0x164 >= mData->mMaxParticles))
        goto none;
    if (!(mState & 0x800))
        *made = AddBurst(count, time, scale);
    return step;
}

// Wii: as many packets as the pool still has, up to count.
bool FastParticleEmitter::AllocateParticlePackets(int count)
{
    for (int i = 0; i < count; i++) {
        mPackets[i] = (FastParticlePacket *)gFastParticlePacketsPool->Alloc();
        if (!mPackets[i]) {
            count = i;
            break;
        }
    }
    if (!count) {
        mParticleCapacity = 0;
        mPacketCount = 0;
        return false;
    }
    if (mData->mFlags & 0x1000) {
        for (int i = 0; i < count; i++) {
            FastParticlePacket *packet = mPackets[i];
            for (int j = 0; j < 16; j++)
                packet->mParticles[j].field_0xc = 1024.0f;
        }
    }
    mPacketCount = count;
    mParticleCapacity = count * 16;
    return true;
}

// Wii's name: what Init does once it has the description, however it came by it.
bool FastParticleEmitter::SharedInitPart2()
{
    if (mData->mFlags & 0x8000)
        mFlags &= ~4;
    if (mData->mFlags & 0x2000)
        mFlags &= ~0x100;
    if (mData->mFlags & 0x80000)
        mFlags |= 0x80;
    mRotationA = mData->mStartRotationA;
    mRotationB = mData->mStartRotationB;
    field_0x180 = mData->mRate;
    mParticleCapacity = mData->mMaxAlive;
    mBurstScale = 1.0f;
    field_0x188 = mData->field_0x20;
    field_0x18c = mData->field_0xa8;
    field_0x1a8 = mData->field_0xc0;
    if (mFlags & 0x10) {
        mState |= 0x800;
        field_0x180 = 1.0f;
    }
    bool endless = true;
    if (field_0x180 < 0.0f && mData->mLifetime > 0.0f) {
        field_0x180 = 0.0f;
        mState |= 4;
        endless = false;
    } else if (mData->mMaxParticles > 0 || mData->field_0x14 > 0.0f) {
        endless = false;
    }
    if (endless)
        mFlags |= 2;
    mAge = 0.0f;
    RotateEmitter(0.0f);
    EVec3 &position = *(EVec3 *)mLocal.m[3];
    position += mData->mOffset;
    ComputeCombinedMatrix();
    mPosition = *(EVec4 *)mCombined.m[3];
    field_0x158 = 0.0f;
    field_0x164 = 0;
    field_0x168 = 0;
    field_0x15c = 0.0f;
    field_0x170 = 0.0f;
    field_0x174 = 0.5f;
    mScale.Set(1.0f, 1.0f, 1.0f, 1.0f);
    field_0xec = field_0x188;
    FreeParticlePacketsInline();
    int count = (mData->mMaxAlive + 15) / 16;
    mPackets = (FastParticlePacket **)MainHeap()->MallocWrapper(count * sizeof(FastParticlePacket *), 0);
    if (!gFastParticlePacketsPool || !AllocateParticlePackets(count))
        return false;
    if ((mData->mFlags & 0x100000) && !(mFlags & 0x10))
        PreRollParticles();
    InitDrawPacket(mBlock, mData->mFlags2);
    InitParticlePackets(this);
    return true;
}

bool FastParticleEmitter::Init(REffectsEmitter &emitter)
{
    mEmitter = &emitter;
    emitter.AddRef();
    mLocal.Id();
    mCombined.Id();
    mState = 0;
    field_0x154 = 1.0f;
    ComputeCombinedMatrix();
    mData = emitter.mData;
    if (!mData)
        return false;
    mTexture = emitter.mTexture;
    mBlock = emitter.mBlock;
    if (!mBlock)
        return false;
    return SharedInitPart2();
}

// Turns the emitter by its two rates, or squares it up when it doesn't turn.
void FastParticleEmitter::RotateEmitter(f32 dt)
{
    EMat4 &matrix = mLocal;
    if (mData->mFlags2 < 0) {
        mRotationA += mData->mRotationRateA * dt;
        mRotationB += mData->mRotationRateB * dt;
        Mat4SetEulerAngles34(-mData->mRotation, mRotationB, mRotationA, matrix);
    } else {
        matrix.m[0][3] = 0.0f;
        matrix.m[0][2] = 0.0f;
        matrix.m[0][1] = 0.0f;
        matrix.m[1][3] = 0.0f;
        matrix.m[1][2] = 0.0f;
        matrix.m[1][0] = 0.0f;
        matrix.m[2][3] = 0.0f;
        matrix.m[2][1] = 0.0f;
        matrix.m[2][0] = 0.0f;
        matrix.m[2][2] = 1.0f;
        matrix.m[1][1] = 1.0f;
        matrix.m[0][0] = 1.0f;
    }
}

void FastParticleEmitter::InitParticlePool()
{
    gsNumberFastParticlePacketsInPool = 666;
    gFastParticlePoolBuffer = MainHeap()->MallocAlignedWrapper(666 * sizeof(FastParticlePacket), 64, 0, 0);
    gFastParticlePacketsPool = new FastAllocPool("Fast Particle Packets", gFastParticlePoolBuffer,
                                                 sizeof(FastParticlePacket), gsNumberFastParticlePacketsInPool);
}

void FastParticleEmitter::Stop()
{
    mState |= 0x804;
    mFlags &= ~2;
    mFlags |= 0x200;
    if (mData->mMaxParticles >= 0)
        field_0x164 = mData->mMaxParticles;
}

// Wii: how long a particle lives when it must die on the last frame of a texture cycle.
f32 FastParticleEmitter::DieOnLastFrame_Lifetime(FastParticlePacket *packet, u32 index)
{
    FastParticlePacket::Particle *particle = &packet->mParticles[index];
    f32 lifetime = mData->mLifetime;
    lifetime = mData->mCycleLength * ((int)(lifetime * mData->mCycleRate) + 1.0f);
    if (mData->mFlags & 0x20000000) {
        f32 start = (particle->mTime & 0xFFF) * (1.0f / 4095.0f);
        lifetime -= start - mData->mCycleLength * (int)(start * mData->mCycleRate);
    }
    lifetime = lifetime >? 0.0f;
    return lifetime;
}

void FastParticleEmitter::Render(ERC *rc)
{
    DoSimulationAndRender(rc);
}

bool FastParticleEmitter::Accept(EffectsVisitor &visitor)
{
    return visitor.Visit(*this);
}

} // namespace Effects
