#ifndef BASE_CORE_ENGINE_DEPENDENCIES_ERTQUANTIZE4D_H
#define BASE_CORE_ENGINE_DEPENDENCIES_ERTQUANTIZE4D_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "common/EVec4.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/engine/dependencies/IRTQuantize.h"

// Wii: ERTQ4CacheNode, one slot of the pixel cache: a packed RGBA colour and how many times it
// came in a row. AddPixel hashes the colour modulo 511.
struct ERTQ4CacheNode {
    u32 mColor; // 0x0
    int mCount; // 0x4  -1 once Compute has run: mColor's palette index is known (GetClosestColor)
};

// A colour's channel by number. PS2 reaches MColormap's palette entry through one, which the
// registers show; EVec4 has no operator[] yet, so this stands in for it.
inline f32 &ColorChannel(EVec4 &color, int i) { return (&color.x)[i]; }

// A YUVA colour as four 8.8 fixed-point numbers. Name and layout ours: a node keeps its centre
// this way, and Classify and GetClosestColor convert a colour once and compare it with each
// node's centre.
struct ERTQ4FixedColor {
    u16 x, y, z, w;

    void Set(const EVec4 &color)
    {
        x = (int)(color.x * 256.0f);
        y = (int)(color.y * 256.0f);
        z = (int)(color.z * 256.0f);
        w = (int)(color.w * 256.0f);
    }
    void Get(EVec4 &color) const
    {
        color.x = x * (1.0f / 256.0f);
        color.y = y * (1.0f / 256.0f);
        color.z = z * (1.0f / 256.0f);
        color.w = w * (1.0f / 256.0f);
    }
};

// Wii: ERTQ4Node, a node of the colour tree, 0x48 bytes. Nodes live in one block and refer to
// each other by 16-bit index, 0 meaning none (IndexToNode, NodeToIndex). Field names ours.
struct ERTQ4Node {
    EVec4 mSum;            // 0x00  the colours (as YUVA) added here
    // How much would be lost by folding this node into its parent (Classify adds each pixel's
    // count, shifted by its level); -1 for the root, which is never folded.
    u32 mError;            // 0x10
    u32 mPixelCount;       // 0x14
    u16 mParent;           // 0x18  index; also the next free node while on the free list
    u16 mChildren[16];     // 0x1A  indices
    u16 mChildMask;        // 0x3A  bit n: mChildren[n] is in use
    ERTQ4FixedColor mCenter; // 0x3C  the middle of the node's cube
    u8 mLevel;             // 0x44
    u8 mPaletteIndex;      // 0x45  this node's entry in mPalette (MColormap)
    u8 mChildIndex;        // 0x46  which of its parent's children this is
    u8 pad_0x47[0x1];

    // Which of the 16 children a colour falls in, one bit for each channel above the centre.
    int GetChildIndex(const ERTQ4FixedColor &color) const
    {
        return (color.x > mCenter.x ? 1 : 0) | (color.y > mCenter.y ? 2 : 0) | (color.z > mCenter.z ? 4 : 0) |
               (color.w > mCenter.w ? 8 : 0);
    }
};

// The largest float, read from memory (GetClosestColor). Name ours.
extern const f32 kMaxDistance; // 0x4FDA90

// Wii: ERTQuantize4D, an octree-style quantizer over four channels (YUVA). Layout from the
// constructor, AddPixel and the tree functions; field names ours.
class ERTQuantize4D : public IRTQuantize {
public:
    // vptr 0x0
    ERTQ4CacheNode mCache[511];  // 0x0004
    void *(*mAlloc)(u32);        // 0x0FFC
    void (*mFree)(void *);       // 0x1000
    u16 mRoot;                   // 0x1004  index
    u16 mFreeList;               // 0x1006  first free node; 1 when empty (Deallocate)
    ERTQ4Node *mNodes;           // 0x1008
    int mState;                  // 0x100C  0 made, 1 after Init, 2 after Compute
    u32 mNodeCount;              // 0x1010
    u32 mMaxColors;              // 0x1014  256 at most (Init)
    u32 mMaxNodes;               // 0x1018  how many fit in the memory Init was given
    u32 mDepth;                  // 0x101C  10 (InitializeCube)
    u8 pad_0x1020[0x4];
    u32 mPaletteSize;            // 0x1024
    u32 mThreshold;              // 0x1028  Reduce folds nodes whose mError is this or less
    u32 mNextThreshold;          // 0x102C  the lowest mError it left, for the next pass
    u32 mShifts[11];             // 0x1030  one for each level, mDepth + 1 of them
    int mClosestIndex;           // 0x105C  ClosestColor's best palette entry so far
    // The palette Compute builds (GetPaletteEntry reads 0x1060 + 16 * index). The empty loop
    // in the constructor is EVec4's empty constructor run over these 256.
    EVec4 mPalette[256];         // 0x1060
    EVec4 mClosestTarget;        // 0x2060  the colour ClosestColor looks for
    f32 mClosestDistance;        // 0x2070  squared
    EMat4 mToYuva;               // 0x2080  RGB to YUV, each 0 to 255
    EMat4 mFromYuva;             // 0x20C0  its inverse
    bool mUseYuva;               // 0x2100  false: the tree works on RGBA as it is

    ERTQuantize4D(); // 0x3BEF70
    // The deleting destructor frees the object on the main heap.
    static void operator delete(void *block) { MainHeap()->Free(block); }
    static void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }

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
    // Undoes TransformToYuva. The Wii inlines it into GetPaletteEntry, so the name is ours.
    void TransformFromYuva(const EVec4 &color, u8 *pixel); // 0x3BC620
    void Reduction();                              // 0x3BF560
    void Reduce(ERTQ4Node *node);                  // 0x3BCC18
    void MColormap(ERTQ4Node *node);               // 0x3BF600
    void ClosestColor(ERTQ4Node *node);            // 0x3BD118
    void PruneLevel(ERTQ4Node *node);              // 0x3BF2D0
    void PruneChild(ERTQ4Node *node);              // 0x3BF390

    // Wii keeps these as functions; PS2 inlines them.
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
    // Takes the first free node, 0 when there are none. Name ours; both builds inline it.
    u16 AllocNode()
    {
        if (!mFreeList)
            return 0;
        u16 index = mFreeList;
        ERTQ4Node *node = &mNodes[index];
        mFreeList = *(u16 *)node;
        return index;
    }
    // The deepest node a colour falls in. Name ours.
    ERTQ4Node *FindNode(ERTQ4Node *node, const ERTQ4FixedColor &color)
    {
        while (1) {
            int index = node->GetChildIndex(color);
            if (!((node->mChildMask >> index) & 1))
                return node;
            node = IndexToNode(node->mChildren[index]);
        }
    }
    // Name ours: the registers around each palette read show an accessor taking an int.
    const EVec4 &GetPaletteColor(int index) const { return mPalette[index]; }
    void FlushAddInline(ERTQ4CacheNode &entry)
    {
        u8 pixel[4];
        EVec4 yuva;
        pixel[0] = entry.mColor;
        pixel[1] = entry.mColor >> 8;
        pixel[2] = entry.mColor >> 16;
        pixel[3] = entry.mColor >> 24;
        TransformToYuva(pixel, yuva);
        Classify(yuva, entry.mCount);
    }
    void FreeNode(u16 index)
    {
        if (index) {
            *(u16 *)IndexToNode(index) = mFreeList;
            mFreeList = index;
        }
    }
    // Wii: gives a node's pixels and colour sum to its parent and frees it.
    void PruneChildInline(ERTQ4Node *node)
    {
        ERTQ4Node *parent = IndexToNode(node->mParent);
        parent->mChildMask &= ~(1 << node->mChildIndex);
        parent->mChildren[node->mChildIndex] = 0;
        parent->mPixelCount += node->mPixelCount;
        f32 *to = &parent->mSum.x;
        f32 *from = &node->mSum.x;
        for (int i = 0; i < 4; i++)
            to[i] += from[i];
        mNodeCount--;
        FreeNode(NodeToIndex(node));
    }
};

#endif
