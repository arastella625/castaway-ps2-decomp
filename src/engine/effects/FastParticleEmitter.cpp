#include "engine/effects/EffectsManager.h"
#include "engine/resource/REffectsEmitter.h"
#include "engine/manager/ETextureManager.h"
#include "base/core/FastAllocPool.h"
#include "common/EVec3Length.h"
#include "common/StringFunctions.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EPS2Graphics.h"
#include "engine/graphics/EPS2RC.h"
#include "engine/resource/ERTexture.h"

// ScreenshotWriter's object is the graphics device itself, which _pGfx points at. One name per
// address, so the wrong one stays.
extern EPS2Graphics gScreenshotWriter; // 0x594FD0

// Wii: FastParticleEmitter (engine/effects2). Its constructors are in EffectsManager.cpp.

#define FLT_MIN 1.1754944e-38f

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
    } else if (mData->mMaxParticles > 0 || mData->mDuration > 0.0f) {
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

// Wii: where the emitter is in the world, pulled towards the camera by field_0x1a8.
void FastParticleEmitter::ComputeCombinedMatrix()
{
    EMat4 local(mLocal);
    local.m[3][3] = 1.0f;
    if (!(mFlags & 0x100)) {
        local.m[3][0] = 0.0f;
        local.m[3][1] = 0.0f;
        local.m[3][2] = 0.0f;
    }
    if (!(mFlags & 0x80)) {
        mCombined.Mult4x4(local, mWorld);
    } else {
        // Only the position of the parent, with y and z the other way round.
        mCombined = local;
        mCombined.m[3][0] = mWorld.m[3][0] + local.m[3][0];
        mCombined.m[3][1] = mWorld.m[3][1] + local.m[3][2];
        mCombined.m[3][2] = mWorld.m[3][2] - local.m[3][1];
    }
    if (*(int *)&field_0x1a8 && EWindow::m_pCurrent3DWindow) {
        const EVec3 &camera = ((E3DWindow *)EWindow::m_pCurrent3DWindow)->mPosition;
        EVec3 toCamera;
        toCamera.x = camera.x - mCombined.m[3][0];
        toCamera.y = camera.y - mCombined.m[3][1];
        toCamera.z = camera.z - mCombined.m[3][2];
        Normalize(toCamera);
        toCamera *= field_0x1a8;
        mCombined.m[3][0] += toCamera.x;
        mCombined.m[3][1] += toCamera.y;
        mCombined.m[3][2] += toCamera.z;
    }
}

// The original compares where the emitter is, not how far it has moved: moved is never read.
// BUG: kept.
void FastParticleEmitter::Update(f32 dt, EVec3 &scale)
{
    if (mFlags & 0x10)
        mState |= 0x800;
    mAge += dt;
    if (mAge < mData->mDelay)
        return;
    if (mData->mDuration > 0.0f && !(mState & 4)) {
        if (!(mState & 0x800) && mAge >= mData->mDuration) {
            mState |= 0x800;
            mAge = mData->mDuration;
            Stop();
        }
    }
    bool expired = false;
    if (mData->field_0x5c > 0.0f && mAge >= mData->field_0x5c)
        expired = true;
    if (field_0x18c != 0.0f) {
        if (mData->field_0xac > FLT_MIN) {
            field_0x18c -=
                dt / mData->field_0xac * mData->field_0xa8;
            if (mData->field_0xa8 > 0.0f) {
                if (field_0x18c <= 0.0f)
                    field_0x18c = 0.0f;
            } else if (field_0x18c >= 0.0f) {
                field_0x18c = 0.0f;
            }
        }
        field_0x188 += field_0x18c * dt;
    }

    if (mData->mFlags & 0x800000) {
        if ((mState & 0x10020) == 0x10020) {
            EVec3 moved(*(EVec3 *)mCombined.m[3]);
            moved -= mStart;
            f32 limit = field_0xec * 0.1f;
            if (((EVec3 *)mCombined.m[3])->MagSq() > limit * limit)
                mState &= ~0x10000;
        }
        if (!(mState & 0x10000)) {
            mStart = *(EVec3 *)mCombined.m[3];
            mScale.Set(1.0f, 1.0f, 1.0f, 1.0f);
            mState |= 0x10000;
        }
    }

    int first = field_0x19e;
    int alive = field_0x19c;
    int died = 0;
    int index = first;
    EMat4 &combined = mCombined;
    for (int left = alive; left != 0; left--) {
        int block = index / 16;
        int slot = index - block * 16;
        FastParticlePacket *packet = mPackets[block];
        f32 &stored = packet->mAges[slot];
        f32 age = stored + dt;
        f32 lifetime = mData->mLifetime;
        if (mData->mFlags & 0x40)
            lifetime = DieOnLastFrame_Lifetime(packet, slot);
        if ((lifetime >= 0.0f && age > lifetime) || expired) {
            stored = lifetime;
            died++;
        } else {
            stored = age;
        }
        index++;
        if (index == mParticleCapacity)
            index = 0;
    }
    if (died) {
        first += died;
        if (first >= mParticleCapacity)
            first -= mParticleCapacity;
        alive -= died;
        field_0x168 += died;
    }
    field_0x19e = first;
    field_0x19c = alive;

    if (mData->mFlags2 < 0) {
        EMat4 &matrix = mLocal;
        mRotationA += mData->mRotationRateA * dt;
        mRotationB += mData->mRotationRateB * dt;
        Mat4SetEulerAngles34(-mData->mRotation, mRotationB, mRotationA, matrix);
    }
    if ((mFlags & 4) || (mData->mFlags & 0x40000000) || *(int *)&field_0x1a8)
        ComputeCombinedMatrix();

    field_0x15c -= dt;
    if (dt != 0.0f && !(mFlags & 0x200)) {
        int tries = dt > 1.0f / 15.0f ? 2 : 1;
        while (tries-- > 0 && field_0x15c <= 0.0f) {
            int made;
            if (UpdateBurst(field_0x19c, 0.0f, &made, scale) <= 0.0f)
                break;
        }
    }

    bool finished = false;
    if (!field_0x19c && ((mState & 0x10) || (mFlags & 0x200))) {
        if (mData->mMaxParticles >= 0)
            finished = field_0x164 >= mData->mMaxParticles;
        else if (!(mFlags & 2))
            finished = true;
    }
    if ((mState & 4) && (mState & 0x10))
        mState |= 0x800;
    mPosition = *(EVec4 *)mCombined.m[3];
    field_0x158 = dt;
    if (mData->mFlags & 0x40000000)
        combined.Id();
    if (finished) {
        mState |= 0x8000;
        if (mFlags & 0x1000)
            mFlags |= 0x2000;
    }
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

// Registers of the graphics chip, by the number a packet's second doubleword names.
enum {
    GS_XYOFFSET_1 = 0x18,
    GS_ALPHA_1 = 0x42,
    GS_TEST_1 = 0x47,
    GS_ZBUF_1 = 0x4E
};

// Bit 32 of ZBUF: draw without writing depth.
#define ZBUF_MASK 0x100000000UL

// Parked: 11 of 455 words differ, all where the two VIF words start: the game reads gVifBase after it has
// made the DMA tag and keeps the two in the other registers. Tried: 88 orders of the two reads, the two
// masks and the tag, with every integer type, and the pair or the whole packet made in an inline.
#ifdef NON_MATCHING
// PS2 only: the vector unit moves and draws the particles. Three packets: the registers, the emitter's
// constants with a reference to each packet of particles, and the registers as they were.
void FastParticleEmitter::DoSimulationAndRender(ERC *erc)
{
    EPS2DrawRC *rc = (EPS2DrawRC *)erc;
    f32 dt = field_0x154;
    int count = field_0x19c;
    u64 *start = rc->GetPacket();
    if (count == 0 || !mTexture || !(dt > 0.005f))
        return;

    u64 oldZBuffer = rc->mModes.mZBuffer;
    u64 oldTest = rc->mModes.mTest;
    u64 oldAlpha = rc->mModes.mAlpha;
    u64 oldOffset = rc->mModes.mXYOffset;
    rc->SetCombineMode(0, 0);
    rc->Texture(mTexture->mTexture, 0);
    rc->FlushChanges(gFlushArgument);

    if (mData->mFlags2 & 0x180000) {
        if (mData->mFlags2 & 0x80000) {
            rc->ModelMatrixId();
        } else if (mData->mFlags2 & 0x100000) {
            EMat4 matrix;
            matrix = mCombined;
            matrix.m[3][0] = 0.0f;
            matrix.m[3][1] = 0.0f;
            matrix.m[3][2] = 0.0f;
            matrix.m[3][3] = 1.0f;
            rc->ModelMatrices(&matrix, 1);
        }
        rc->SetProgram(5);
    } else {
        rc->SetProgram(4);
    }

    u64 alpha;
    if (mData->mFlags & 0x80)
        alpha = 0x8000000048;
    else if (mData->mFlags & 0x100)
        alpha = 0x8000000042;
    else
        alpha = 0x8000000044;

    u64 depthTest = ((u64)mData->mAlphaReference << 4) | (mData->mAlphaReference ? 0xB : 3) |
                    (mData->mFlags2 & 8 ? 0x1C000 : 0x18000) | (!(mData->mFlags2 & 1) ? 0x40000 : 0x20000);

    int halfWidth = gScreenshotWriter.mActualScreenXSize >> 1;
    int halfHeight = gScreenshotWriter.mActualScreenYSize >> 1;
    u64 *packet = rc->Reserve(6);
    if (!packet) {
        rc->SetPacket(start);
        return;
    }
    packet[0] = 0x10000005;
    packet[1] = 0x5000000511000000;
    packet += 2;
    packet[0] = 0x1000000000008004;
    packet[1] = 0xE;
    packet += 2;
    packet[0] = alpha;
    packet[1] = GS_ALPHA_1;
    packet += 2;
    packet[0] = depthTest;
    packet[1] = GS_TEST_1;
    packet += 2;
    packet[0] = (!(mData->mFlags2 & 0x10000000) ? rc->mModes.mZBuffer | ZBUF_MASK : 0) |
                (mData->mFlags2 & 0x10000000 ? rc->mModes.mZBuffer & ~ZBUF_MASK : 0);
    packet[1] = GS_ZBUF_1;
    packet += 2;
    packet[0] = (u64)((0x800 - halfWidth) << 4) | ((u64)((0x800 - halfHeight) << 4) << 32);
    packet[1] = GS_XYOFFSET_1;
    packet += 2;
    rc->SetPacket(packet);
    if (!packet) {
        rc->SetPacket(start);
        return;
    }
    packet = rc->Reserve(mPacketCount + 13);
    if (!packet) {
        rc->SetPacket(start);
        return;
    }
    u32 offset = (u16)gVifOffset | 0x2000000;
    u32 base = (u16)gVifBase;
    packet[0] = 0x10000009;
    packet[1] = 0;
    packet += 2;
    packet[0] = 0x11000000;
    packet[1] = 0x0100010105000000;
    packet += 2;
    packet[0] = (u64)(base | 0x3000000) | ((u64)offset << 32);
    packet[1] = 0x6C0703A300000000;
    {
        EMat4 *matrix = (EMat4 *)(packet + 2);
        *matrix = mCombined;
        EVec4 *screen = (EVec4 *)(matrix + 1);
        screen->Set(2048.0f, 2048.0f, 2000.1f, 2000.0f);
        EVec4 *size = screen + 1;
        f32 width = (f32)gScreenshotWriter.mActualScreenXSize;
        f32 height = (f32)gScreenshotWriter.mActualScreenYSize;
        size->Set(1.0f, width / height, width * 0.5f, width * 0.5f);
        EVec4 *time = size + 1;
        time->Set(0.0f, 255.0f, field_0x154, 0.0f);
        packet += 16;
    }
    packet[0] = ((u64)mBlock << 32) | 0x3000000C;
    packet[1] = 0;
    packet += 2;

    {
        int first = field_0x19e;
        int last = -1;
        while (count != 0) {
            int index = first / 16;
            int offset = first - index * 16;
            FastParticlePacket *particles = mPackets[index];
            int number = 16 - offset < count ? 16 - offset : count;
            if (index == last) {
                particles->mSecondRange = ((offset + number) << 8) | offset;
            } else {
                particles->mRange = ((offset + number) << 8) | offset;
                particles->mSecondRange = 0;
                if (number < 16)
                    last = index;
                packet[0] = ((u64)particles << 32) | 0x30000030;
                packet[1] = 0;
                packet += 2;
            }
            first += number;
            count -= number;
            if (first >= mParticleCapacity)
                first -= mParticleCapacity;
        }
    }
    packet[0] = 0x10000001;
    packet[1] = 0x13000000;
    packet += 2;
    packet[0] = 0x0200010E03000049;
    packet[1] = 0;
    packet += 2;
    rc->SetPacket(packet);
    if (!packet) {
        rc->SetPacket(start);
        return;
    }
    packet = rc->Reserve(6);
    if (!packet) {
        rc->SetPacket(start);
        return;
    }
    packet[0] = 0x10000005;
    packet[1] = 0x5000000500000000;
    packet += 2;
    packet[0] = 0x1000000000008004;
    packet[1] = 0xE;
    packet += 2;
    packet[0] = oldAlpha;
    packet[1] = GS_ALPHA_1;
    packet += 2;
    packet[0] = oldTest;
    packet[1] = GS_TEST_1;
    packet += 2;
    packet[0] = oldZBuffer;
    packet[1] = GS_ZBUF_1;
    packet += 2;
    packet[0] = oldOffset;
    packet[1] = GS_XYOFFSET_1;
    packet += 2;
    rc->SetPacket(packet);
    if (!packet) {
        rc->SetPacket(start);
        return;
    }
    FlushCache(0);
}
#endif

bool FastParticleEmitter::Accept(EffectsVisitor &visitor)
{
    return visitor.Visit(*this);
}

} // namespace Effects
