#include "engine/graphics/PSystem.h"
#include "base/ngc/EEKernel.h"
#include "engine/effects/EffectsManager.h"

// LLRemoveNode's body, which PEmitterReset inlines.
static inline void Unlink(LLList *list, LLNode *node)
{
    if (node == list->mHead) {
        list->mHead = node->mNext;
        if (!list->mHead)
            list->mTail = 0;
    } else if (node == list->mTail) {
        list->mTail = node->mPrev;
    }
    if (node->mPrev)
        node->mPrev->mNext = node->mNext;
    if (node->mNext)
        node->mNext->mPrev = node->mPrev;
    if (--list->mCount < 0)
        list->mCount = 0;
    node->mNext = 0;
    node->mPrev = 0;
}

void LLRemoveNode(LLList *list, LLNode *node)
{
    Unlink(list, node);
}

void *MemPoolAlloc(MemPool *pool)
{
    if (!pool || !pool->mFreeItems)
        return 0;
    MemPoolItem *item = pool->mFreeItems;
    pool->mFreeItems = item->mNext;
    item->mPrev = 0;
    item->mNext = pool->mUsedItems;
    if (pool->mUsedItems)
        pool->mUsedItems->mPrev = item;
    pool->mUsedItems = item;
    pool->mUsed++;
    return item + 1;
}

// MemPoolFree's body, which PEmitterReset inlines. MemPoolFree itself can't call it: that adds a word.
static inline int FreeItem(MemPool *pool, void *block)
{
    MemPoolItem *item = (MemPoolItem *)block - 1;
    if (pool->mUsed == 0)
        return -1;
    if (item == pool->mUsedItems)
        pool->mUsedItems = item->mNext;
    if (item->mPrev)
        item->mPrev->mNext = item->mNext;
    if (item->mNext)
        item->mNext->mPrev = item->mPrev;
    item->mPrev = 0;
    item->mNext = pool->mFreeItems;
    pool->mFreeItems = item;
    pool->mUsed--;
    return 0;
}

int MemPoolFree(MemPool *pool, void *block)
{
    MemPoolItem *item = (MemPoolItem *)block - 1;
    if (pool->mUsed == 0)
        return -1;
    if (item == pool->mUsedItems)
        pool->mUsedItems = item->mNext;
    if (item->mPrev)
        item->mPrev->mNext = item->mNext;
    if (item->mNext)
        item->mNext->mPrev = item->mPrev;
    item->mPrev = 0;
    item->mNext = pool->mFreeItems;
    pool->mFreeItems = item;
    pool->mUsed--;
    return 0;
}

// LLDeleteNode's body, which PEmitterUnReg inlines.
static inline void DeleteNode(LLList *list, LLNode *node)
{
    LLRemoveNode(list, node);
    if (list->mFree && node->mData && (node->mFlags >> 30) == 0)
        list->mFree(&node->mData);
    if (node->mFlags >= 0)
        MemPoolFree(g_LLNodeMemPool, node);
}

void LLDeleteNode(LLList *list, LLNode *node)
{
    DeleteNode(list, node);
}

void PEmitterUnReg(PSystem *system, PEmitter *emitter)
{
    if (emitter->mNode) {
        emitter->mNode->mFlags |= 0x40000000;
        DeleteNode(emitter->mSystem->mEmitters, emitter->mNode);
        emitter->mNode = 0;
        emitter->mSystem = 0;
    }
}

// Walks the list and does nothing with it.
void PSystemIsEmpty(PSystem *system)
{
    if (system) {
        void *data;
        system->mEmitters->mCurrent = system->mEmitters->mHead;
        while ((data = system->mEmitters->mCurrent ? system->mEmitters->mCurrent->mData : 0) != 0)
            system->mEmitters->mCurrent = system->mEmitters->mCurrent->mNext;
    }
}

void PSystemClean(PSystem *system)
{
    if (system) {
        PEmitter *emitter;
        system->mEmitters->mCurrent = system->mEmitters->mHead;
        while ((emitter = system->mEmitters->mCurrent ? (PEmitter *)system->mEmitters->mCurrent->mData
                                                      : 0) != 0) {
            system->mEmitters->mCurrent = system->mEmitters->mCurrent->mNext;
            PEmitterReset(emitter);
            if (emitter->mOnRemove)
                emitter->mOnRemove(emitter->mContext);
            PEmitterUnReg(system, emitter);
            PEmitterDestroy(&emitter);
        }
    }
}

// Takes a particle whose life is over off the emitter's list and gives it back to the pool.
// Unlink and FreeItem without their tests of the counts.
static inline void KillParticle(PEmitter *emitter, Particle *particle)
{
    LLList *list = emitter->mParticles;
    LLNode *node = &particle->mLinks;
    if (node == list->mHead) {
        list->mHead = node->mNext;
        if (!list->mHead)
            list->mTail = 0;
    } else if (node == list->mTail) {
        list->mTail = node->mPrev;
    }
    if (node->mPrev)
        node->mPrev->mNext = node->mNext;
    if (node->mNext)
        node->mNext->mPrev = node->mPrev;
    list->mCount--;
    node->mNext = 0;
    node->mPrev = 0;
    MemPoolItem *item = (MemPoolItem *)particle - 1;
    if (item == g_pParticlePool->mUsedItems)
        g_pParticlePool->mUsedItems = item->mNext;
    if (item->mPrev)
        item->mPrev->mNext = item->mNext;
    if (item->mNext)
        item->mNext->mPrev = item->mPrev;
    item->mPrev = 0;
    item->mNext = g_pParticlePool->mFreeItems;
    g_pParticlePool->mFreeItems = item;
    g_pParticlePool->mUsed--;
}

// Moves a particle by dt with the vector unit: drag and the emitter's force change the velocity,
// the old position and velocity are kept, and life.x becomes the part of its life that is over.
// A macro: as an inline function the pointers are set up before the loop.
#define MOVE_PARTICLE(particle, life, type, emitter, dt)                                         \
    {                                                                                            \
        int enabled = DI();                                                                      \
        asm volatile("qmtc2 %4,$vf2\n\t"                                                         \
            "lqc2 $vf1,0(%3)\n\t"                                                                \
            "lqc2 $vf4,0(%0)\n\t"                                                                \
            "lqc2 $vf5,0x10(%0)\n\t"                                                             \
            "lqc2 $vf6,0x20(%0)\n\t"                                                             \
            "lqc2 $vf7,0x30(%0)\n\t"                                                             \
            "lqc2 $vf8,0(%1)\n\t"                                                                \
            "vdiv $Q,$vf5w,$vf4w\n\t"                                                            \
            "vmulx.xyz $vf9,$vf5,$vf2x\n\t"                                                      \
            "vmulx.xyz $vf8,$vf8,$vf2x\n\t"                                                      \
            "vadd.xyz $vf7,$vf0,$vf6\n\t"                                                        \
            "nop\n\t"                                                                            \
            "vmulx.xyz $vf9,$vf9,$vf1x\n\t"                                                      \
            "vmulw.xyz $vf8,$vf8,$vf1w\n\t"                                                      \
            "vadd.xyz $vf6,$vf0,$vf4\n\t"                                                        \
            "vaddq.x $vf11,$vf0,$Q\n\t"                                                          \
            "vadd.xyz $vf5,$vf5,$vf9\n\t"                                                        \
            "nop\n\t"                                                                            \
            "sqc2 $vf6,0x20(%0)\n\t"                                                             \
            "sqc2 $vf7,0x30(%0)\n\t"                                                             \
            "vmulx.xyz $vf10,$vf5,$vf2x\n\t"                                                     \
            "vadd.xyz $vf5,$vf5,$vf8\n\t"                                                        \
            "nop\n\t"                                                                            \
            "nop\n\t"                                                                            \
            "vadd.xyz $vf4,$vf4,$vf10\n\t"                                                       \
            "sqc2 $vf11,0(%2)\n\t"                                                               \
            "sqc2 $vf5,0x10(%0)\n\t"                                                             \
            "sqc2 $vf4,0(%0)"                                                                    \
            : : "r"(&particle->mPosition), "r"(&emitter->mForce), "r"(&life),                    \
                "r"(&type->mForces), "r"(dt));                                                   \
        if (enabled)                                                                             \
            EI();                                                                                \
    }

// result = a + (b - a) * part.
static inline void Blend(EVec4 *result, const EVec4 *a, const EVec4 *b, f32 part)
{
    int enabled = DI();
    asm volatile("lqc2 $vf4,0(%1)\n\t"
        "lqc2 $vf5,0(%2)\n\t"
        "mfc1 $8,%3\n\t"
        "qmtc2 $8,$vf6\n\t"
        "vmulax.xyzw $ACC,$vf5,$vf6x\n\t"
        "vmsubax.xyzw $ACC,$vf4,$vf6x\n\t"
        "vmaddw.xyzw $vf9,$vf4,$vf0w\n\t"
        "sqc2 $vf9,0(%0)"
        : : "r"(result), "r"(a), "r"(b), "f"(part) : "$8");
    if (enabled)
        EI();
}

static inline void Multiply(EVec3 &result, const EVec3 &a, const EVec3 &b)
{
    result.x = a.x * b.x;
    result.y = a.y * b.y;
    result.z = a.z * b.z;
}

static inline f32 Lerp(f32 a, f32 b, f32 part)
{
    return a + (b - a) * part;
}

// Types 0 and 1 (0x3FEC80, 0x3FF4C0) each set up a static of their own on the first call, which
// we can't write yet.
// Moves the particles and has each one drawn by the emitter's own function.
void ParticleProcess(PEmitter *emitter, f32 dt)
{
    EVec3 push;
    EVec4 box;
    EVec4 color;
    EVec4 life;
    PEmitterType *type = emitter->mType;
    EVec4 *colorPointer = &color;
    EVec4 *boxPointer = &box;
    bool turbulent = false;
    if (dt > 0.0f && type->mTurbulence.x + type->mTurbulence.y + type->mTurbulence.z != 0.0f)
        turbulent = true;
    Particle *particle;
    emitter->mParticles->mCurrent = emitter->mParticles->mHead;
    while ((particle = (Particle *)emitter->mParticles->mCurrent) != 0) {
        emitter->mParticles->mCurrent = emitter->mParticles->mCurrent->mNext;
        particle->mAge += dt;
        if (particle->mAge >= particle->mLife) {
            KillParticle(emitter, particle);
            continue;
        }
        MOVE_PARTICLE(particle, life, type, emitter, dt);
        f32 part = life.x;
        if (turbulent && emitter->field_0x84 >= type->mTurbulenceStart) {
            Effects::Rand2f();
            Multiply(push, *g_particleRandomVector, type->mTurbulence);
            particle->mVelocity += push;
        }
        if ((emitter->mFlags & 4) && !emitter->mHidden) {
            f32 blend;
            if (part <= type->mColorTimes[0]) {
                blend = part * type->mColorRates[0];
                Blend(colorPointer, &type->mColors[0], &type->mColors[1], blend);
            } else if (part <= type->mColorTimes[1]) {
                blend = (part - type->mColorTimes[0]) * type->mColorRates[1];
                Blend(colorPointer, &type->mColors[1], &type->mColors[2], blend);
            } else {
                blend = (part - type->mColorTimes[1]) * type->mColorRates[2];
                Blend(colorPointer, &type->mColors[2], &type->mColors[3], blend);
            }
            f32 size;
            f32 growth;
            if (part < type->mSizeTime) {
                growth = part * type->mSizeRates[0];
                size = Lerp(type->mSizes[0], type->mSizes[1], growth);
            } else {
                growth = (part - type->mSizeTime) * type->mSizeRates[1];
                size = Lerp(type->mSizes[1], type->mSizes[2], growth);
            }
            f32 angle = particle->mSpin + particle->mSpin * particle->mAge;
            if (emitter->mDraw)
                emitter->mDraw(particle, boxPointer, colorPointer, emitter->mSubmitContext,
                               angle + type->mAngle, size);
        }
    }
}

// Only ages the particles, and copies the position and velocity of each to the buffer.
void ParticleProcessType2(PEmitter *emitter, f32 dt)
{
    ParticleTrail *trail = (ParticleTrail *)g_particleBuffer;
    Particle *particle;
    emitter->mParticles->mCurrent = emitter->mParticles->mHead;
    while ((particle = (Particle *)emitter->mParticles->mCurrent) != 0) {
        emitter->mParticles->mCurrent = emitter->mParticles->mCurrent->mNext;
        particle->mAge += dt;
        if (particle->mAge >= particle->mLife) {
            KillParticle(emitter, particle);
        } else if ((emitter->mFlags & 4) && !emitter->mHidden) {
            trail->mPosition = *(u128 *)&particle->mPosition;
            trail->mVelocity = *(u128 *)&particle->mVelocity;
            trail++;
        }
    }
    g_particleCount = emitter->mFlags & 4 ? emitter->mParticles->mCount : 0;
}

// A paused emitter's particles are drawn without moving, except the second type's. One that
// stops when it is empty goes away after its last update.
void PEmitterSubmitParticles(PEmitter *emitter, f32 dt)
{
    f32 step = emitter->mFlags & 1 ? 0.0f : dt;
    PSystem *system = emitter->mSystem;
    if (emitter->mBeforeSubmit)
        emitter->mBeforeSubmit(emitter->mSubmitContext);
    if (emitter->mType->mFlags & 0x80000)
        ParticleProcessType1(emitter, step);
    else if (emitter->mType->mFlags & 0x100000)
        ParticleProcessType2(emitter, dt);
    else if (emitter->mType->mFlags & 0x200000)
        ParticleProcess(emitter, step);
    else if (emitter->mType->mFlags & 0x2000000)
        ParticleProcess(emitter, step);
    else
        ParticleProcessType0(emitter, step);
    if (emitter->mAfterSubmit)
        emitter->mAfterSubmit(emitter->mSubmitContext);
    if ((emitter->mFlags & 0x4000) && emitter->mParticles->mCount == 0) {
        if (--emitter->mUpdatesLeft <= 0) {
            if (emitter->mOnRemove)
                emitter->mOnRemove(emitter->mContext);
            PEmitterUnReg(system, emitter);
            PEmitterDestroy(&emitter);
        }
    }
}

void PEmitterReset(PEmitter *emitter)
{
    LLNode *node;
    emitter->mParticles->mCurrent = emitter->mParticles->mHead;
    while ((node = emitter->mParticles->mCurrent) != 0) {
        emitter->mParticles->mCurrent = emitter->mParticles->mCurrent->mNext;
        Unlink(emitter->mParticles, node);
        FreeItem(g_pParticlePool, node);
    }
    emitter->field_0x58 = 0.0f;
    emitter->field_0x84 = 0.0f;
    emitter->mFlags |= 6;
}

// Keeps strcpy a call: written straight into PEmitterDestroy, GCC copies the text in place.
static inline void SetName(char *name, const char *text)
{
    strcpy(name, text);
}

static inline void SaveWalk(LLList *list)
{
    if (g_savedWalkCount < 8)
        g_savedWalks[g_savedWalkCount++] = list->mCurrent;
}

static inline void RestoreWalk(LLList *list)
{
    if (g_savedWalkCount)
        list->mCurrent = g_savedWalks[--g_savedWalkCount];
}

static inline void DestroyList(LLList **list)
{
    LLNode *node;
    SaveWalk(*list);
    (*list)->mCurrent = (*list)->mHead;
    while ((node = (*list)->mCurrent) != 0) {
        (*list)->mCurrent = (*list)->mCurrent->mNext;
        LLDeleteNode(*list, node);
    }
    RestoreWalk(*list);
    MemPoolFree(g_LLListMemPool, *list);
    *list = 0;
}

void PEmitterDestroy(PEmitter **emitterPointer)
{
    PEmitter *emitter = *emitterPointer;
    if (emitter->mNode)
        PEmitterUnReg(emitter->mSystem, emitter);
    LLNode *node;
    emitter->mParticles->mCurrent = emitter->mParticles->mHead;
    while ((node = emitter->mParticles->mCurrent) != 0) {
        emitter->mParticles->mCurrent = emitter->mParticles->mCurrent->mNext;
        Unlink(emitter->mParticles, node);
        FreeItem(g_pParticlePool, node);
    }
    DestroyList(&emitter->mParticles);
    SetName(emitter->mName, "DELETED");
    FreeItem(g_pEmitterPool, emitter);
    *emitterPointer = 0;
}
