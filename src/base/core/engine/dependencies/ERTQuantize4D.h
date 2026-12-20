#ifndef BASE_CORE_ENGINE_DEPENDENCIES_ERTQUANTIZE4D_H
#define BASE_CORE_ENGINE_DEPENDENCIES_ERTQUANTIZE4D_H

#include "common/types.h"
#include "common/EVec4.h"
#include "base/core/engine/dependencies/EAHeap.h"

// Wii: IRTQuantize, the interface of the colour quantizers (ERTQuantize for RGB, ERTQuantize4D
// for RGBA). Its Wii vtable has 8 slots, all pure. On PS2 the derived class's vptr is at 0 (GCC
// 2.95 puts a class's own vptr after its fields, so this one comes from a base) and its
// destructor is the last slot, after Deallocate: the base declares the seven below and no
// virtual destructor of its own here.
class IRTQuantize {
public:
    virtual bool Init(u32 a, u32 b, void *(*alloc)(u32), void (*free)(void *), bool c) = 0;
    virtual void AddPixel(u8 *pixel) = 0;
    virtual void Compute() = 0;
    virtual int GetPaletteSize() = 0;
    virtual void GetPaletteEntry(int index, u8 *pixel) = 0;
    virtual int GetClosestColor(u8 *pixel) = 0;
    virtual void Deallocate() = 0;
};

// Wii: ERTQ4CacheNode, one slot of the pixel cache: a packed RGBA colour and how many times it
// came in a row. AddPixel hashes the colour modulo 511.
struct ERTQ4CacheNode {
    u32 mColor; // 0x0
    u32 mCount; // 0x4
};

// Wii: ERTQ4Node, a node of the colour tree, 0x48 bytes. Nodes live in one block and refer to
// each other by 16-bit index, 0 meaning none (IndexToNode, NodeToIndex). Field names ours.
struct ERTQ4Node {
    EVec4 mSum;            // 0x00  the colours (as YUVA) added here
    u32 field_0x10;        // 0x10  -1 for the root (InitializeCube)
    u32 mPixelCount;       // 0x14
    u16 mParent;           // 0x18  index; also the next free node while on the free list
    u16 mChildren[16];     // 0x1A  indices
    u16 mChildMask;        // 0x3A  bit n: mChildren[n] is in use
    u8 pad_0x3c[0x8];
    u8 mLevel;             // 0x44
    u8 pad_0x45[0x1];
    u8 mChildIndex;        // 0x46  which of its parent's children this is
    u8 pad_0x47[0x1];
};

// Wii: ERTQuantize4D, an octree-style quantizer over four channels (YUVA). Layout from the
// constructor, AddPixel and the tree functions; field names ours.
class ERTQuantize4D : public IRTQuantize {
public:
    // vptr 0x0
    ERTQ4CacheNode mCache[511];  // 0x0004
    u32 field_0xffc;             // 0x0FFC
    void (*mFree)(void *);       // 0x1000
    u16 mRoot;                   // 0x1004  index
    u16 mFreeList;               // 0x1006  first free node; 1 when empty (Deallocate)
    ERTQ4Node *mNodes;           // 0x1008
    u32 field_0x100c;            // 0x100C
    int mNodeCount;              // 0x1010
    u8 pad_0x1014[0x8];
    u32 mDepth;                  // 0x101C  10 (InitializeCube)
    u8 pad_0x1020[0x4];
    u32 mPaletteSize;            // 0x1024
    u8 pad_0x1028[0x8];
    u32 mShifts[11];             // 0x1030  one for each level, mDepth + 1 of them
    u8 pad_0x105c[0x4];
    // The palette Compute builds (GetPaletteEntry reads 0x1060 + 16 * index). The empty loop
    // in the constructor is EVec4's empty constructor run over these 256.
    EVec4 mPalette[256];         // 0x1060
    u8 pad_0x2060[0x98];

    ERTQuantize4D(); // 0x3BEF70
    // The deleting destructor frees the object on the main heap.
    static void operator delete(void *block) { MainHeap()->Free(block); }

    virtual bool Init(u32 a, u32 b, void *(*alloc)(u32), void (*free)(void *), bool c); // 0x3BC0B0
    virtual void AddPixel(u8 *pixel);              // 0x3BF1B8
    virtual void Compute();                        // 0x3BF480
    virtual int GetPaletteSize();                  // 0x3BF728
    virtual void GetPaletteEntry(int index, u8 *pixel); // 0x3BF730
    virtual int GetClosestColor(u8 *pixel);        // 0x3BCDF0
    virtual void Deallocate();                     // 0x3BF018
    virtual ~ERTQuantize4D();                      // 0x3BEFB8

    static void *DefaultAlloc(u32 size); // 0x3BF060
    static void DefaultFree(void *block); // 0x3BF098

    void InitializeCube();                         // 0x3BF0C8
    ERTQ4Node *InitializeNode(u8 childIndex, u32 level, ERTQ4Node *parent, const EVec4 &color); // 0x3BC340
    void FlushAdd(ERTQ4CacheNode &entry);          // 0x3BF258
    void TransformToYuva(u8 *pixel, EVec4 &out);   // 0x3BC490
    void Classify(const EVec4 &color, int count);  // 0x3BC878
    void PruneLevel(ERTQ4Node *node);              // 0x3BF2D0
    void PruneChild(ERTQ4Node *node);              // 0x3BF390

    // Wii keeps these four as functions; PS2 inlines them.
    ERTQ4Node *IndexToNode(u16 index)
    {
        if (index)
            return &mNodes[index];
        return 0;
    }
    u16 NodeToIndex(const ERTQ4Node *node)
    {
        u16 index;
        if (node)
            index = node - mNodes;
        else
            index = 0;
        return index;
    }
    void FreeNode(u16 index)
    {
        if (index) {
            *(u16 *)IndexToNode(index) = mFreeList;
            mFreeList = index;
        }
    }
};

#endif
