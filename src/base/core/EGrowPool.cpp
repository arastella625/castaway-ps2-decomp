#include "base/core/EGrowPool.h"
#include "base/core/engine/dependencies/EAHeap.h"

EGrowPool::EGrowPool()
{
    Init();
}

EGrowPool::~EGrowPool()
{
    Reset();
}

void EGrowPool::Init()
{
    mFree = 0;
    mSegments = 0;
    mSize = 0;
}

// Takes a new segment, keeps its first block for the caller and puts the others on the free list.
// Blocks end at the segment's end, so the spare bytes are at the front, after the link.
void *EGrowPool::Grow()
{
    void *block;
    if (mSize > kMaxPooledSize) {
        block = MainHeap()->MallocAlignedWrapper(mSize, 16, 0, 0);
    } else {
        Link *segment = (Link *)MainHeap()->MallocAlignedWrapper(kSegmentSize, 16, 0, 0);
        if (segment) {
            segment->mNext = mSegments;
            mSegments = segment;
            int count = (kSegmentSize - 8) / mSize;
            block = (char *)segment + kSegmentSize - count * mSize;
            for (int i = 1; i < count; i++) {
                Link *link = (Link *)((char *)segment + kSegmentSize - i * mSize);
                link->mNext = mFree;
                mFree = link;
            }
        } else {
            block = 0;
        }
    }
    return block;
}

void EGrowPool::Reset()
{
    if (mSize > kMaxPooledSize) {
        FreeUnusedSegments();
    } else {
        Link *segment = mSegments;
        mFree = 0;
        while (segment) {
            Link *next = segment->mNext;
            MainHeap()->Free(segment);
            segment = next;
        }
        mSegments = 0;
    }
}

// Gives whole free segments back to the heap. With pooled blocks it first splits the segments into
// those at or above the highest 4 KB-aligned one's end and the rest, because only a segment in the
// second group can start off the 4 KB grid, then files every free block under its segment and
// counts. A segment with a block in use keeps its place and its free blocks go back on the list.
void EGrowPool::FreeUnusedSegments()
{
    if (mSize == 0)
        return;
    if (mSize > kMaxPooledSize) {
        while (mFree) {
            Link *block = mFree;
            if (block) {
                mFree = block->mNext;
                MainHeap()->Free(block);
            }
        }
        return;
    }

    u32 highest = 0;
    Link *segment;
    for (segment = mSegments; segment; segment = segment->mNext) {
        if (((u32)segment & 0xFFF) && (u32)segment > highest)
            highest = (u32)segment;
        segment->mBlocks = 0;
    }
    u32 limit = highest + kSegmentSize;

    Link *low = 0;
    Link *lowTail = 0;
    Link *high = 0;
    segment = mSegments;
    while (segment) {
        Link *next = segment->mNext;
        if ((u32)segment >= limit) {
            segment->mNext = high;
            high = segment;
        } else {
            segment->mNext = low;
            low = segment;
            if (!lowTail)
                lowTail = segment;
        }
        segment = next;
    }

    Link *block = mFree;
    while (block) {
        Link *next = block->mNext;
        if ((u32)block >= limit) {
            segment = (Link *)((u32)block & 0xFFFFF000);
        } else {
            for (segment = low; segment; segment = segment->mNext) {
                if ((u32)block >= (u32)segment && (u32)block < (u32)segment + kSegmentSize)
                    break;
            }
        }
        block->mNext = segment->mBlocks;
        segment->mBlocks = block;
        block = next;
    }

    Link *all = high;
    if (lowTail) {
        lowTail->mNext = all;
        all = low;
    }
    mFree = 0;
    mSegments = 0;
    int perSegment = (kSegmentSize - 8) / mSize;
    segment = all;
    while (segment) {
        block = segment->mBlocks;
        Link *blocks = block;
        Link *next = segment->mNext;
        int count = 0;
        for (; block; block = block->mNext)
            count++;
        if (count == perSegment) {
            MainHeap()->Free(segment);
        } else {
            block = blocks;
            while (block) {
                Link *nextBlock = block->mNext;
                block->mNext = mFree;
                mFree = block;
                block = nextBlock;
            }
            segment->mNext = mSegments;
            mSegments = segment;
        }
        segment = next;
    }
}
