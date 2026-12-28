#include "engine/graphics/PSystem.h"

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
