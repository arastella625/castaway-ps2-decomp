#include "base/core/GeneralAllocator.h"
#include "base/ngc/EEKernel.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"

extern "C" void *malloc(u32 size); // 0x3C0600, from the main heap

namespace EA {
namespace Allocator {

GeneralAllocator::GeneralAllocator(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                                   CoreFreeFunction coreFree, void *context)
{
    field_0x0 = 0;
    mFastBinFlags = 0;
    field_0x8 = true;
    memset(mFastBins, 0, sizeof(mFastBins));
    memset(mBins, 0, sizeof(mBins));
    memset(mBinBitmap, 0, sizeof(mBinBitmap));
    mTopChunk = 0;
    mLastRemainder = 0;
    memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
    field_0x478 = 0;
    field_0x47c = 0;
    field_0x480 = true;
    field_0x484 = false;
    field_0x488 = 9;
    field_0x489 = 10;
    field_0x48c = 0;
    field_0x490 = 0;
    field_0x494 = 0;
    field_0x498 = 0;
    field_0x49c = 0;
    field_0x4a0 = 0;
    field_0x4a4 = 0;
    field_0x4a8 = 0;
    field_0x4ac = 0;
    memset(field_0x4b0, 0, 0x10);
    field_0x4c0 = 0;
    field_0x4c4 = 0;
    field_0x4c8 = 0x100;
    mAssertionFailureFunction = 0;
    mAssertionFailureContext = 0;
    mTraceFunction = 0;
    mTraceContext = 0;
    field_0x4dc = 0;
    field_0x4e0 = 0;
    field_0x4e4 = 0;
    field_0x4e8 = 0x1000;
    field_0x4ec = 0x400000;
    field_0x4f0 = 0x100000;
    field_0x4f4 = 0;
    mName[0] = 0;
    mHeapID = 0;
    mMutex = 0;
    memset(mMutexData, 0, sizeof(mMutexData));
    mFillFree = 0xDD;
    mFillDelayedFree = 0xDE;
    mFillNew = 0xCD;
    mFillGuard = 0xAB;
    mFillUnusedCore = 0xFE;
    field_0x565 = 0;
    mAssertionFailureFunction = AssertionFailureFunctionDefault;
    mAssertionFailureContext = this;
    mTraceFunction = TraceFunctionDefault;
    mTraceContext = this;
    Init(core, size, shouldFreeCore, shouldTrimCore, coreFree, context);
}

// What to call for each allocator once it is set up. Names ours.
struct InitCallbackNode {
    void (*mFunction)(GeneralAllocator *allocator, bool init, void *context); // 0x0
    void *mContext;                                                           // 0x4
    InitCallbackNode *mNext;                                                  // 0x8
};
extern InitCallbackNode *gInitCallbacks; // 0x49F8D0

int GetPageSize(); // 0x3D8610  returns 0x1000. Name ours

// Empties every list, the first time only, and then takes the memory given, if there is any.
bool GeneralAllocator::Init(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                            CoreFreeFunction coreFree, void *context)
{
    if (!field_0x0) {
        field_0x0 = 1;
        SetOption(1, 1);
        PPMMutexAutoLock lock(mMutex);
        mFastBinFlags = 0x40;
        memset(mFastBins, 0, sizeof(mFastBins));
        memset(mBins, 0, sizeof(mBins));
        for (int i = 0; i < 127; i++) {
            Chunk *bin = (Chunk *)&mBins[i * 2];
            bin->mPrev = bin;
            bin->mNext = bin;
        }
        memset(mBinBitmap, 0, sizeof(mBinBitmap));
        mTopChunk = GetUnsortedBin();
        mLastRemainder = 0;
        memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
        mHeadCoreBlock.mPrev = &mHeadCoreBlock;
        mHeadCoreBlock.mNext = &mHeadCoreBlock;
        field_0x478 = 0;
        field_0x47c = 0;
        field_0x49c = 0;
        field_0x4a0 = 0;
        field_0x4a4 = 0x10000;
        field_0x4a8 = 0x20000;
        field_0x4ac = 0;
        mFastBinFlags = (mFastBinFlags & 1) | 0x48;
        memset(field_0x4b0, 0, 0x10);
        field_0x4b8 = field_0x4b0;
        field_0x4bc = field_0x4b0;
        field_0x4dc = 0x40000;
        field_0x4e0 = 0x10000;
        field_0x4e4 = (u32)mTopChunk;
        field_0x4e8 = GetPageSize();
    }
    if (core || size)
        AddCore(core, size, shouldFreeCore, shouldTrimCore, coreFree, context);
    if (!field_0x565) {
        field_0x565 = 1;
        for (volatile InitCallbackNode *node = gInitCallbacks; node; node = node->mNext)
            node->mFunction(this, true, node->mContext);
    }
    return true;
}

void GeneralAllocator::AssertionFailureFunctionDefault(const char *text, void *context)
{
    TraceFunctionDefault(text, context);
}

void GeneralAllocator::SetAssertionFailureFunction(DebugFunction function, void *context)
{
    mAssertionFailureFunction = function;
    mAssertionFailureContext = context;
}

void GeneralAllocator::TraceFunctionDefault(const char *text, void *context)
{
}

void *GeneralAllocator::Malloc(u32 size, int flags)
{
    PPMMutexAutoLock lock(mMutex);
    return MallocInternal(size, flags);
}

void GeneralAllocator::Free(void *block)
{
    PPMMutexAutoLock lock(mMutex);
    FreeInternal(block);
}

void *GeneralAllocator::MallocAligned(u32 size, u32 alignment, u32 offset, int flags)
{
    PPMMutexAutoLock lock(mMutex);
    return MallocAlignedInternal(size, alignment, offset, flags);
}

void *GeneralAllocator::Calloc(u32 count, u32 size, int flags)
{
    PPMMutexAutoLock lock(mMutex);
    return CallocInternal(count, size, flags);
}

// The size word before a block includes the word itself. Up to 32 bytes are cleared a word at a
// time, the rest by memset.
void *GeneralAllocator::CallocInternal(u32 count, u32 size, int flags)
{
    void *block = MallocInternal(count * size, flags);
    if (block) {
        u32 blockSize = ((u32 *)block)[-1] & 0x7FFFFFF8;
        if (blockSize - 4 > 32) {
            memset(block, 0, blockSize - 4);
        } else {
            u32 *word = (u32 *)block;
            switch (((long)blockSize - 4) / 4) {
            case 8: *word++ = 0;
            case 7: *word++ = 0;
            case 6: *word++ = 0;
            case 5: *word++ = 0;
            case 4: *word++ = 0;
            case 3: *word++ = 0;
            case 2: *word++ = 0;
            case 1: *word++ = 0;
            }
        }
    }
    return block;
}

void GeneralAllocator::SetAllocatorName(const char *name)
{
    if (name) {
        strncpy(mName, name, sizeof(mName));
        mName[sizeof(mName) - 1] = 0;
    }
}

void GeneralAllocator::UnlinkCoreBlock(CoreBlock *block)
{
    block->mPrev->mNext = block->mNext;
    block->mNext->mPrev = block->mPrev;
}

GeneralAllocator::CoreBlock *GeneralAllocator::FindCoreBlockForAddress(const void *address) const
{
    for (CoreBlock *block = mHeadCoreBlock.mPrev; block != &mHeadCoreBlock; block = block->mPrev) {
        if ((u32)address >= (u32)block && (u32)address < (u32)block + block->mSize)
            return block;
    }
    return 0;
}

// Gives a block back to whoever supplied it. Returns whether there was someone to take it.
bool GeneralAllocator::FreeCore(CoreBlock *block, bool trim)
{
    bool freed = false;
    if (block->mShouldFree || (trim && block->mShouldTrim)) {
        if (block->mCoreFree) {
            block->mCoreFree(this, block, block->mSize, block->mContext);
            freed = true;
        }
    }
    return freed;
}

// malloc's sizes are 64-bit in places: the constants these come from are longs.
#define MIN_CHUNK_SIZE 16L
#define SIZE_MASK 0x7FFFFFF8
#define FLAG_MASK 0x80000007

typedef GeneralAllocator::Chunk Chunk;

static inline Chunk *ChunkAt(void *base, int offset)
{
    return (Chunk *)((u8 *)base + offset);
}

static inline u32 GetChunkSize(const Chunk *chunk)
{
    return chunk->mSize & SIZE_MASK;
}

static inline u32 RoundUp(u32 size, u32 step)
{
    size--;
    return (size + step) & -step;
}

// The chunk that a request needs: 4 bytes more, in steps of 8, and at least 16.
static inline u32 RequestToChunkSize(u32 size)
{
    return size + 11 <= 16 ? 16 : (size + 11) & ~7;
}

static inline void Unlink(Chunk *chunk)
{
    chunk->mPrev->mNext = chunk->mNext;
    chunk->mNext->mPrev = chunk->mPrev;
}

inline void GeneralAllocator::AddUnsorted(Chunk *chunk)
{
    Chunk *bin = GetUnsortedBin();
    Chunk *next = bin->mNext;
    chunk->mPrev = bin;
    chunk->mNext = next;
    bin->mNext = chunk;
    next->mPrev = chunk;
}

inline void GeneralAllocator::MakeTopChunk(Chunk *chunk, u32 size)
{
    SetTopChunk(chunk);
    chunk->mSize = size | kPriorInUse;
    ChunkAt(chunk, size)->mPriorSize = size;
}

// Whether a chunk is one of the two at the end of a core block.
inline bool GeneralAllocator::IsFence(Chunk *chunk) const
{
    if (GetChunkSize(chunk) < 16) {
        CoreBlock *core = FindCoreBlockForAddress(chunk);
        if (core && (u32)chunk >= (u32)core + core->mSize - 16)
            return true;
    }
    return false;
}

// A free chunk to cut from when no bin has one: the first over 8 KB or at the end of its core
// block, or else the largest.
GeneralAllocator::Chunk *GeneralAllocator::FindAndSetNewTopChunk()
{
    Chunk *top = GetUnsortedBin();
    u32 topSize = 0;
    for (CoreBlock *core = mHeadCoreBlock.mPrev; core != &mHeadCoreBlock; core = core->mPrev) {
        Chunk *fence = ChunkAt(ChunkAt(core, core->mSize), -16);
        Chunk *chunk = core->mFirstChunk;
        while (chunk < fence) {
            u32 size = GetChunkSize(chunk);
            Chunk *next = ChunkAt(chunk, size);
            if ((next->mSize & kPriorInUse) == 0) {
                if (size > 0x2000 || next == fence) {
                    top = chunk;
                    goto found;
                }
                if (size > topSize) {
                    top = chunk;
                    topSize = size;
                }
            }
            chunk = next;
        }
    }
found:
    if (top != GetUnsortedBin()) {
        Unlink(top);
        top->mNext = top;
        top->mPrev = top;
    }
    mTopChunk = top;
    return top;
}

void GeneralAllocator::FreeInternal(void *block)
{
    if (block) {
        Chunk *chunk = ChunkAt(block, -8);
        u32 size = GetChunkSize(chunk);
        if (size <= mFastBinFlags && field_0x8) {
            mFastBinFlags |= 1;
            Chunk **bin = &mFastBins[(size >> 3) - 2];
            chunk->mNext = *bin;
            chunk->mSize |= 0x80000004;
            *bin = chunk;
        } else if ((chunk->mSize & kMapped) == 0) {
            Chunk *next = ChunkAt(chunk, size);
            u32 nextSize = GetChunkSize(next);
            if ((chunk->mSize & kPriorInUse) == 0) {
                u32 priorSize = chunk->mPriorSize;
                size += priorSize;
                chunk = ChunkAt(chunk, -priorSize);
                chunk->mSize = size | kPriorInUse;
                next->mPriorSize = size;
                Unlink(chunk);
            }
            if (ChunkAt(next, nextSize)->mSize & kPriorInUse) {
                next->mSize &= ~kPriorInUse;
                next->mPriorSize = size;
            } else {
                size += nextSize;
                Unlink(next);
                chunk->mSize = size | kPriorInUse;
                ChunkAt(chunk, size)->mPriorSize = size;
            }
            if (chunk != mTopChunk && next != mTopChunk)
                AddUnsorted(chunk);
            else
                MakeTopChunk(chunk, size);
            if (size >= 0x10000) {
                if (IsFence(ChunkAt(chunk, size)) && size >= field_0x4dc)
                    TrimCore(field_0x4e0);
            }
        }
    }
}

int GeneralAllocator::DescribeData(const void *data, u32 size, char *text, u16 *wideText, u32 textSize)
{
    if (textSize < 5) {
        if (textSize) {
            if (text)
                text[0] = 0;
            if (wideText)
                wideText[0] = 0;
        }
        return 0;
    }
    const char digits[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                             '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
    u32 count = (textSize - 2) / 4;
    if (count > size)
        count = size;
    if (text) {
        memset(text, ' ', textSize);
        text[textSize - 1] = 0;
    }
    if (wideText) {
        memset(wideText, ' ', textSize * 2);
        wideText[textSize - 1] = 0;
    }
    if (text)
        text[count * 3 - 1] = '\t';
    if (wideText)
        wideText[count * 3 - 1] = '\t';
    const char *bytes = (const char *)data;
    for (u32 i = 0; i < count; i++) {
        char high = digits[(bytes[i] & 0xF0) >> 4];
        char low = digits[bytes[i] & 15];
        if (text) {
            text[i * 3] = high;
            text[i * 3 + 1] = low;
            if ((u8)bytes[i] < ' ' || (u8)bytes[i] > '~' || bytes[i] == '"' || bytes[i] == '\'')
                text[count * 3 + i] = '.';
            else
                text[count * 3 + i] = bytes[i];
        }
        if (wideText) {
            wideText[i * 3] = high;
            wideText[i * 3 + 1] = low;
            if (bytes[i] < ' ' || bytes[i] == '"' || bytes[i] == '\'')
                wideText[count * 3 + i] = '.';
            else
                wideText[count * 3 + i] = bytes[i];
        }
    }
    return 0;
}

int GeneralAllocator::DescribeChunk(Chunk *chunk, char *text, u32 size, bool endRecord)
{
    char *start = text;
    void *block = ChunkAt(chunk, 8);
    u32 blockSize = GetChunkSize(chunk) - 8;
    if (size >= 20) {
        int length = Snprintf(text, size, "addr: 0x%08x%c", block, field_0x488);
        text += length;
        size -= length;
    }
    if (size >= 31) {
        int length = Snprintf(text, size, "size: %10u (%8x)%c", blockSize, blockSize, field_0x488);
        text += length;
        size -= length;
    }
    if (size >= 266) {
        char data[256];
        memset(data, 0, sizeof(data));
        DescribeData(block, blockSize, data, 0, sizeof(data));
        int length = Snprintf(text, size, "data: %s%c", data, field_0x488);
        text += length;
        size -= length;
    }
    u32 isInternal = chunk->mSize & kInternal;
    if (isInternal || (chunk->mSize & kMapped)) {
        if (size >= 25)
            text += Snprintf(text, size, "attr: %s %s%c", isInternal ? "internal" : "",
                             chunk->mSize & kMapped ? "mapped" : "", field_0x488);
    }
    if (endRecord) {
        *text++ = field_0x489;
        *text = 0;
    }
    return text - start;
}

#ifdef NON_MATCHING
// 13 of 259 words differ, all of them registers: the bin walk's end pointer against its mask, and
// the last chunk's size word. About 30 shapes tried.
// Aligned memory: a larger block with the chunks before and after it cut off and freed.
void *GeneralAllocator::MallocAlignedInternal(u32 size, u32 alignment, u32 offset, int flags)
{
    if (alignment <= 8 && offset == 0)
        return MallocInternal(size, flags);
    if (alignment < 16)
        alignment = 16;
    if (alignment & (alignment - 1)) {
        alignment--;
        alignment |= alignment >> 1;
        alignment |= alignment >> 2;
        alignment |= alignment >> 4;
        alignment |= alignment >> 8;
        alignment |= alignment >> 16;
        alignment++;
    }
    if (offset & 7)
        offset = (int)(offset + 7) & ~7;
    u32 chunkSize = RequestToChunkSize(size);
    Chunk *chunk;
    if (flags & 4) {
        // A free chunk of just this size that happens to be aligned.
        chunk = GetUnsortedBin();
        Chunk *bin = chunk;
        while ((chunk = chunk->mNext) != bin) {
            if (GetChunkSize(chunk) == chunkSize
                && (!alignment || (((u32)ChunkAt(chunk, 8) + offset) & (alignment - 1)) == 0)) {
                ChunkAt(chunk, chunkSize)->mSize |= kPriorInUse;
                Unlink(chunk);
                return ChunkAt(chunk, 8);
            }
        }
        // The game reads the bin's first link as the bin.
        chunk = mBins[chunkSize < 512 ? chunkSize >> 3 : GetLargeBinIndex(chunkSize)];
        Chunk *start = chunk;
        bin = start;
        while ((chunk = chunk->mNext) != bin) {
            if (GetChunkSize(chunk) == chunkSize
                && (!alignment || (((u32)ChunkAt(chunk, 8) + offset) & (alignment - 1)) == 0)) {
                ChunkAt(chunk, chunkSize)->mSize |= kPriorInUse;
                Unlink(chunk);
                return ChunkAt(chunk, 8);
            }
        }
    }
    void *block = MallocInternal(chunkSize + alignment + offset + 16, flags);
    if (block) {
        chunk = ChunkAt(block, -8);
        if (((u32)block + offset) % alignment) {
            u32 last = alignment - 1;
            u32 address = (u32)ChunkAt((void *)(((u32)block + offset + last) & -alignment), -8) - offset;
            if ((int)(address - (u32)chunk) < 16)
                address += alignment;
            Chunk *aligned = (Chunk *)address;
            u32 leadSize = (u32)aligned - (u32)chunk;
            u32 rest = GetChunkSize(chunk) - leadSize;
            if (chunk->mSize & kMapped) {
                aligned->mPriorSize = chunk->mPriorSize + leadSize;
                aligned->mSize = rest | kMapped;
                ChunkAt(aligned, rest)->mPriorSize = rest;
                return ChunkAt(aligned, 8);
            }
            aligned->mSize = rest | kPriorInUse;
            ChunkAt(aligned, rest)->mPriorSize = rest;
            ChunkAt(aligned, rest)->mSize |= kPriorInUse;
            chunk->mSize = (chunk->mSize & FLAG_MASK) | leadSize;
            aligned->mPriorSize = leadSize;
            u32 saved = field_0x48c;
            field_0x48c = 0;
            FreeInternal(block);
            field_0x48c = saved;
            chunk = aligned;
        }
        if ((chunk->mSize & kMapped) == 0) {
            u32 rest = GetChunkSize(chunk);
            if (rest > chunkSize + MIN_CHUNK_SIZE) {
                rest -= chunkSize;
                Chunk *tail = ChunkAt(chunk, chunkSize);
                tail->mSize = rest | kPriorInUse;
                Chunk *next = ChunkAt(tail, rest);
                chunk->mSize = (chunk->mSize & FLAG_MASK) | chunkSize;
                u32 nextSize = GetChunkSize(next);
                if (ChunkAt(next, nextSize)->mSize & kPriorInUse) {
                    u32 saved = field_0x48c;
                    field_0x48c = 0;
                    FreeInternal(ChunkAt(tail, 8));
                    field_0x48c = saved;
                } else {
                    rest += nextSize;
                    Unlink(next);
                    tail->mSize = rest | kPriorInUse;
                    ChunkAt(tail, rest)->mPriorSize = rest;
                    if (tail != mTopChunk && next != mTopChunk)
                        AddUnsorted(tail);
                    else
                        MakeTopChunk(tail, rest);
                }
            }
        }
        return ChunkAt(chunk, 8);
    }
    return 0;
}
#endif

// Grows into the chunk after it when that one is free, or else moves the block.
void *GeneralAllocator::ReallocInternal(void *block, u32 size, int flags)
{
    void *result = 0;
    if (!block)
        return MallocInternal(size, flags);
    u32 chunkSize = RequestToChunkSize(size);
    Chunk *chunk = ChunkAt(block, -8);
    u32 oldSize = GetChunkSize(chunk);
    if ((chunk->mSize & kMapped) == 0) {
        u32 newSize;
        if (oldSize >= chunkSize) {
            newSize = oldSize;
        } else {
            Chunk *next = ChunkAt(chunk, oldSize);
            if (next == mTopChunk) {
                u32 nextSize = GetChunkSize(next);
                newSize = oldSize + nextSize;
                if ((long)nextSize + oldSize >= chunkSize + MIN_CHUNK_SIZE) {
                    u32 rest = newSize - chunkSize;
                    Chunk *top = ChunkAt(chunk, chunkSize);
                    chunk->mSize = (chunk->mSize & FLAG_MASK) | chunkSize;
                    MakeTopChunk(top, rest);
                    return block;
                }
            } else {
                u32 nextSize = GetChunkSize(next);
                if ((ChunkAt(next, nextSize)->mSize & kPriorInUse) == 0) {
                    newSize = oldSize + nextSize;
                    if (newSize >= chunkSize) {
                        Unlink(next);
                        goto split;
                    }
                }
            }
            result = MallocInternal(chunkSize - 7, flags);
            if (result) {
                Chunk *moved = ChunkAt(result, -8);
                newSize = GetChunkSize(moved);
                if (moved == next) {
                    newSize += oldSize;
                } else {
                    if (oldSize - 4 > 32) {
                        memcpy(result, block, oldSize - 4);
                    } else {
                        u32 *to = (u32 *)result;
                        const u32 *from = (const u32 *)block;
                        switch (((long)oldSize - 4) / 4) {
                        case 8: *to++ = *from++;
                        case 7: *to++ = *from++;
                        case 6: *to++ = *from++;
                        case 5: *to++ = *from++;
                        case 4: *to++ = *from++;
                        case 3: *to++ = *from++;
                        case 2: *to++ = *from++;
                        case 1: *to++ = *from++;
                        }
                    }
                    FreeInternal(block);
                    return ChunkAt(moved, 8);
                }
            } else {
                return 0;
            }
        }
    split:
        u32 rest = newSize - chunkSize;
        if (rest < 16) {
            chunk->mSize = (chunk->mSize & FLAG_MASK) | newSize;
            ChunkAt(chunk, newSize)->mSize |= kPriorInUse;
        } else {
            Chunk *tail = ChunkAt(chunk, chunkSize);
            chunk->mSize = (chunk->mSize & FLAG_MASK) | chunkSize;
            tail->mSize = rest | kPriorInUse;
            ChunkAt(tail, rest)->mPriorSize = rest;
            ChunkAt(tail, rest)->mSize |= kPriorInUse;
            u32 saved = field_0x48c;
            field_0x48c = 0;
            FreeInternal(ChunkAt(tail, 8));
            field_0x48c = saved;
        }
        result = ChunkAt(chunk, 8);
    }
    return result;
}
// Joins the fast bins' chunks to their free neighbours and puts them in the unsorted bin. On a
// heap with no fast bin size yet it sets the heap up instead.
void GeneralAllocator::ClearFastBins()
{
    if (!field_0x8)
        return;
    if (mFastBinFlags) {
        Chunk *unsorted = GetUnsortedBin();
        Chunk **last = &mFastBins[(mFastBinFlags >> 3) - 2];
        Chunk **bin = mFastBins;
        do {
            Chunk *chunk = *bin;
            if (chunk) {
                *bin = 0;
                do {
                    Chunk *following = chunk->mNext;
                    chunk->mSize &= 0x7FFFFFFB;
                    u32 size = GetChunkSize(chunk);
                    Chunk *next = ChunkAt(chunk, size);
                    u32 nextSize = GetChunkSize(next);
                    if ((chunk->mSize & kPriorInUse) == 0) {
                        u32 priorSize = chunk->mPriorSize;
                        size += priorSize;
                        chunk = ChunkAt(chunk, -priorSize);
                        chunk->mSize = size | kPriorInUse;
                        next->mPriorSize = size;
                        Unlink(chunk);
                    }
                    if (ChunkAt(next, nextSize)->mSize & kPriorInUse) {
                        next->mSize &= ~kPriorInUse;
                        next->mPriorSize = size;
                    } else {
                        size += nextSize;
                        Unlink(next);
                        chunk->mSize = size | kPriorInUse;
                        ChunkAt(chunk, size)->mPriorSize = size;
                    }
                    if (chunk != mTopChunk && next != mTopChunk) {
                        Chunk *first = unsorted->mNext;
                        chunk->mPrev = unsorted;
                        chunk->mNext = first;
                        unsorted->mNext = chunk;
                        first->mPrev = chunk;
                    } else {
                        MakeTopChunk(chunk, size);
                    }
                    chunk = following;
                } while (chunk);
            }
        } while (bin++ != last);
        mFastBinFlags &= ~1;
    } else {
        Init(0, 0, true, false, 0, 0);
    }
}

// How many bytes a block can hold; 0 for one that is not in use.
u32 GeneralAllocator::GetUsableSize(void *block)
{
    PPMMutexAutoLock lock(mMutex);
    if (block) {
        Chunk *chunk = ChunkAt(block, -8);
        u32 size = GetChunkSize(chunk);
        if (chunk->mSize & kMapped)
            return size - 8;
        if (ChunkAt(chunk, size)->mSize & kPriorInUse)
            return size - 4;
    }
    return 0;
}

// Fills in a new core block's header and makes one free chunk of the rest, with two small ones
// after it as a fence.
static inline Chunk *MakeCoreChunk(GeneralAllocator::CoreBlock *core, u32 size)
{
    Chunk *chunk = core->mFirstChunk;
    u32 offset = (u32)chunk - (u32)core;
    chunk->mPriorSize = 0;
    chunk->mSize = (size - offset) | GeneralAllocator::kPriorInUse;
    long space = GetChunkSize(chunk) - MIN_CHUNK_SIZE;
    u32 chunkSize = space;
    chunk->mSize = (chunk->mSize & FLAG_MASK) | chunkSize;
    Chunk *fence = ChunkAt(chunk, chunkSize);
    fence->mPriorSize = chunkSize;
    fence->mSize = 8;
    fence = ChunkAt(chunk, chunkSize + 8);
    fence->mPriorSize = 8;
    fence->mSize = 8 | GeneralAllocator::kPriorInUse;
    return chunk;
}

static inline void UnlinkCore(GeneralAllocator::CoreBlock *block)
{
    block->mPrev->mNext = block->mNext;
    block->mNext->mPrev = block->mPrev;
}

// FreeCore's body, which TrimCore inlines.
static inline bool FreeCoreInline(GeneralAllocator *allocator, GeneralAllocator::CoreBlock *block,
                                  bool trim)
{
    bool freed = false;
    if (block->mShouldFree || (trim && block->mShouldTrim)) {
        if (block->mCoreFree) {
            block->mCoreFree(allocator, block, block->mSize, block->mContext);
            freed = true;
        }
    }
    return freed;
}

static inline void LinkCoreBlock(GeneralAllocator::CoreBlock *head, GeneralAllocator::CoreBlock *core)
{
    core->mNext = head;
    core->mPrev = head->mPrev;
    head->mPrev = core;
    core->mPrev->mNext = core;
}

// Gives the heap memory to use. With no address it gets the memory itself.
bool GeneralAllocator::AddCore(void *memory, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                               CoreFreeFunction coreFree, void *context)
{
    PPMMutexAutoLock lock(mMutex);
    if (memory) {
        if (size >= 64) {
            if (size % field_0x4e8)
                size &= -field_0x4e8;
            if (size & 15) {
                long whole = size / 16 * MIN_CHUNK_SIZE;
                size = whole;
            }
            CoreBlock *core = (CoreBlock *)memory;
            core->mFirstChunk = (Chunk *)(((int)core + (int)sizeof(CoreBlock) + 7) & ~7);
            core->mSize = size;
            core->field_0x8 = size;
            core->field_0xc = 0;
            core->mShouldFree = shouldFreeCore;
            core->mShouldTrim = shouldFreeCore;
            core->field_0x18 = shouldTrimCore;
            core->mCoreFree = coreFree;
            core->mContext = context;
            LinkCoreBlock(&mHeadCoreBlock, core);
            Chunk *chunk = MakeCoreChunk(core, size);
            Chunk *oldTop = mTopChunk;
            bool hadTop = oldTop != GetUnsortedBin();
            SetTopChunk(chunk);
            if (oldTop != GetUnsortedBin() && hadTop)
                AddUnsorted(oldTop);
            return true;
        }
    } else if (size) {
        Chunk *chunk = AddCoreInternal(RoundUp(size, field_0x4e8));
        if (chunk) {
            Chunk *oldTop = mTopChunk;
            SetTopChunk(chunk);
            if (oldTop != GetUnsortedBin())
                AddUnsorted(oldTop);
            return true;
        }
    }
    return false;
}

// A chunk of just this size from new memory; the rest of it becomes the top chunk.
GeneralAllocator::Chunk *GeneralAllocator::ExtendCoreInternal(u32 size)
{
    Chunk *chunk = 0;
    u32 chunkSize = 0;
    bool isTop = false;
    if (!field_0x4c0) {
        chunk = AddCoreInternal(size);
        if (chunk) {
            Chunk *oldTop = mTopChunk;
            SetTopChunk(chunk);
            if (oldTop != GetUnsortedBin())
                AddUnsorted(oldTop);
            chunkSize = GetChunkSize(chunk);
            isTop = true;
        }
    }
    if (chunk && chunkSize > size) {
        u32 rest = chunkSize - size;
        Chunk *tail = ChunkAt(chunk, size);
        chunk->mSize = size | kPriorInUse;
        tail->mPriorSize = size;
        tail->mSize = rest;
        ChunkAt(tail, rest)->mPriorSize = rest;
        if (isTop)
            SetTopChunk(tail);
        else
            AddUnsorted(tail);
    }
    return chunk;
}

// Memory from the main heap, at least as much as the heap grows by at a time. When there is not
// that much it asks for three quarters, and so on down to what is needed.
GeneralAllocator::Chunk *GeneralAllocator::AddCoreInternal(u32 size)
{
    u32 needed = RoundUp(size, field_0x4e8);
    u32 coreSize = needed;
    if (coreSize < field_0x4ec)
        coreSize = RoundUp(field_0x4ec, field_0x4e8);
    CoreBlock *core = 0;
    do {
        core = (CoreBlock *)malloc(coreSize);
        if (core)
            break;
        coreSize = coreSize * 3 / 4;
    } while (coreSize >= needed);
    if (!core)
        return 0;
    bool isFirst = mHeadCoreBlock.mNext != &mHeadCoreBlock;
    core->mFirstChunk = (Chunk *)(((int)core + (int)sizeof(CoreBlock) + 7) & ~7);
    core->mSize = coreSize;
    core->field_0x8 = coreSize;
    core->field_0xc = 0;
    core->mShouldFree = isFirst;
    core->mShouldTrim = true;
    core->field_0x18 = isFirst;
    core->mCoreFree = 0;
    core->mContext = 0;
    LinkCoreBlock(&mHeadCoreBlock, core);
    return MakeCoreChunk(core, coreSize);
}

// Gives back the core blocks that are one free chunk. Returns how much that was.
u32 GeneralAllocator::TrimCore(u32 size)
{
    PPMMutexAutoLock lock(mMutex);
    u32 freed = 0;
    CoreBlock *core = mHeadCoreBlock.mPrev;
    while (core != &mHeadCoreBlock) {
        if (core->mShouldFree) {
            Chunk *fence = ChunkAt(ChunkAt(core, core->mSize), -16);
            if ((fence->mSize & kPriorInUse) == 0) {
                Chunk *chunk = ChunkAt(fence, -fence->mPriorSize);
                if ((u32)chunk < (u32)core->mFirstChunk + 16) {
                    Chunk *prev = chunk->mPrev;
                    Chunk *next = chunk->mNext;
                    CoreBlock *block = core;
                    CoreBlock *saved = core;
                    Unlink(chunk);
                    core = core->mNext;
                    UnlinkCore(block);
                    u32 coreSize = block->mSize;
                    if (FreeCoreInline(this, block, false)) {
                        freed += coreSize;
                        if (chunk == mTopChunk) {
                            mTopChunk = GetUnsortedBin();
                            FindAndSetNewTopChunk();
                        }
                    } else {
                        chunk->mPrev = prev;
                        chunk->mNext = next;
                        prev->mNext = chunk;
                        next->mPrev = chunk;
                        LinkCoreBlock(core, saved);
                        core = saved;
                    }
                }
            }
        }
        core = core->mPrev;
    }
    return freed;
}

// The bin of a size from 512 up: the steps grow with the size.
int GeneralAllocator::GetLargeBinIndex(u32 size)
{
    int index;
    if ((size >> 6) <= 32)
        index = (size >> 6) + 56;
    else if ((size >> 9) <= 20)
        index = (size >> 9) + 91;
    else if ((size >> 12) <= 10)
        index = (size >> 12) + 110;
    else if ((size >> 15) <= 4)
        index = (size >> 15) + 119;
    else if ((size >> 18) <= 2)
        index = (size >> 18) + 124;
    else
        index = 126;
    return index;
}

} // namespace Allocator
} // namespace EA

#ifdef NON_MATCHING
// What the heaps' mutex pointer points to: a recursive lock whose count is kept here, with a
// kernel semaphore only for the waits. The field names are ours.
struct PPMMutex {
    int mSemaId;           // 0x0
    volatile int mOwner;   // 0x4  the holder's thread id
    volatile int mCount;   // 0x8
    volatile int mWaiting; // 0xC
};

// Not compared: tools/asm_filter.py refuses DisableInterrupts' loop. The filter does not count
// inline assembly, so the loop looks shorter than its six instructions.
int PPMMutexLock(void *block)
{
    PPMMutex *mutex = (PPMMutex *)block;
    int thread = GetThreadId();
    if (mutex->mCount && mutex->mOwner == thread) {
        mutex->mCount++;
    } else {
        DisableInterrupts();
        while (mutex->mCount) {
            mutex->mWaiting++;
            EnableInterrupts();
            WaitSema(mutex->mSemaId);
            DisableInterrupts();
        }
        mutex->mOwner = thread;
        mutex->mCount++;
        EnableInterrupts();
    }
    return mutex->mCount;
}

int PPMMutexUnlock(void *block)
{
    PPMMutex *mutex = (PPMMutex *)block;
    DisableInterrupts();
    mutex->mCount--;
    int count = mutex->mCount;
    if (count == 0 && mutex->mWaiting) {
        mutex->mWaiting--;
        EnableInterrupts();
        SignalSema(mutex->mSemaId);
    } else {
        EnableInterrupts();
    }
    return count;
}
#endif
