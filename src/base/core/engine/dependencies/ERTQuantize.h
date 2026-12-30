#ifndef BASE_CORE_ENGINE_DEPENDENCIES_ERTQUANTIZE_H
#define BASE_CORE_ENGINE_DEPENDENCIES_ERTQUANTIZE_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/engine/dependencies/IRTQuantize.h"

// Wii: ERTQCacheNode, one slot of the pixel cache: a packed RGB colour and how many times it
// came in a row.
struct ERTQCacheNode {
    u32 mColor; // 0x0
    int mCount; // 0x4  -1 once Compute has run: mColor's palette index is known (GetClosestColor)
};

// Wii: ERTQNode, a node of the colour tree, 0x38 bytes. Nodes refer to each other by 16-bit
// index, 0 meaning none. Field names ours, the same as ERTQ4Node's.
struct ERTQNode {
    EVec3 mCenter;       // 0x00  the middle of the node's cube
    EVec3 mSum;          // 0x0C  the colours (as YUV) added here
    u32 mError;          // 0x18  -1 for the root, which is never folded
    u32 mPixelCount;     // 0x1C
    u16 mParent;         // 0x20
    u16 mChildren[8];    // 0x22
    u8 mChildMask;       // 0x32  bit n: mChildren[n] is in use
    u8 mLevel;           // 0x33
    u8 mPaletteIndex;    // 0x34  this node's entry in mPalette (MColormap)
    u8 mChildIndex;      // 0x35  which of its parent's children this is
    u8 pad_0x36[0x2];

    // Which of the 8 children a colour falls in, one bit for each channel above the centre.
    int GetChildIndex(const EVec3 &color) const
    {
        return (color.x > mCenter.x ? 1 : 0) | (color.y > mCenter.y ? 2 : 0) | (color.z > mCenter.z ? 4 : 0);
    }
};

// The largest float, read from memory (GetClosestColor). Name ours.
extern const f32 kMaxDistanceRgb; // 0x4FDA8C

// Wii: ERTQuantize, an octree quantizer over three channels (YUV). ERTQuantize4D is the same
// code with a fourth. Layout from the constructor, Init and the tree functions; field names ours.
class ERTQuantize : public IRTQuantize {
public:
    // vptr 0x0
    EMat4 mToYuv;                // 0x0010  RGB to YUV, each 0 to 255
    EMat4 mFromYuv;              // 0x0050  its inverse
    ERTQCacheNode mCache[511];   // 0x0090
    void *(*mAlloc)(u32);        // 0x1088
    void (*mFree)(void *);       // 0x108C
    u16 mRoot;                   // 0x1090  index
    u16 mFreeList;               // 0x1092  first free node; 1 when empty (Deallocate)
    ERTQNode *mNodes;            // 0x1094
    int mState;                  // 0x1098  0 made, 1 after Init, 2 after Compute
    u32 mNodeCount;              // 0x109C
    u32 mMaxColors;              // 0x10A0  256 at most (Init)
    u32 mMaxNodes;               // 0x10A4  how many fit in the memory Init was given
    u32 mDepth;                  // 0x10A8  10 (InitializeCube)
    u8 pad_0x10ac[0x4];
    u32 mPaletteSize;            // 0x10B0
    u32 mThreshold;              // 0x10B4  Reduce folds nodes whose mError is this or less
    u32 mNextThreshold;          // 0x10B8  the lowest mError it left, for the next pass
    u32 mShifts[11];             // 0x10BC  one for each level
    int mClosestIndex;           // 0x10E8  ClosestColor's best palette entry so far
    EVec3 mPalette[256];         // 0x10EC
    EVec3 mClosestTarget;        // 0x1CEC  the colour ClosestColor looks for
    f32 mClosestDistance;        // 0x1CF8  squared
    bool mUseYuv;                // 0x1CFC  false: the tree works on RGB as it is

    ERTQuantize(); // 0x3BE4D8
    static void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }
    // The deleting destructor frees the object on the main heap.
    static void operator delete(void *block) { MainHeap()->Free(block); }

    virtual bool Init(u32 maxColors, u32 maxBytes, void *(*alloc)(u32), void (*free)(void *),
                      bool useYuv);                // 0x3BB290
    virtual void AddPixel(u8 *pixel);              // 0x3BE830
    virtual void Compute();                        // 0x3BEAF8
    virtual int GetPaletteSize();                  // 0x3BEDC8
    virtual void GetPaletteEntry(int index, u8 *pixel); // 0x3BEDD8
    virtual int GetClosestColor(u8 *pixel);        // 0x3BBE20
    virtual void Deallocate();                     // 0x3BE580
    virtual ~ERTQuantize();                        // 0x3BE520

    static void *DefaultAlloc(u32 size);  // 0x3BE5C8
    static void DefaultFree(void *block); // 0x3BE600

    void InitializeCube();                         // 0x3BE630
    ERTQNode *InitializeNode(u8 childIndex, u32 level, ERTQNode *parent, const EVec3 &center); // 0x3BE718
    void FlushAdd(ERTQCacheNode &entry);           // 0x3BE8C8
    void TransformToYuv(u8 *pixel, EVec3 &out);    // 0x3BB518
    // Undoes TransformToYuv. The Wii inlines it into GetPaletteEntry, so the name is ours.
    void TransformFromYuv(const EVec3 &color, u8 *pixel); // 0x3BB698
    void Classify(const EVec3 &color, int count);  // 0x3BB890
    void PruneLevel(ERTQNode *node);               // 0x3BE938
    void PruneChild(ERTQNode *node);               // 0x3BE9F8
    void Reduction();                              // 0x3BEBD0
    void Reduce(ERTQNode *node);                   // 0x3BBC40
    void MColormap(ERTQNode *node);                // 0x3BEC70
    int GetFullPaletteSize();                      // 0x3BEDD0
    void ClosestColor(ERTQNode *node);             // 0x3BEE28

    // Wii keeps these as functions; PS2 inlines them.
    ERTQNode *IndexToNode(u16 index)
    {
        return index ? &mNodes[index] : 0;
    }
    u16 NodeToIndex(const ERTQNode *node)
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
    // Takes the first free node, 0 when there are none. Name ours; both builds inline it.
    u16 AllocNode()
    {
        if (!mFreeList)
            return 0;
        u16 index = mFreeList;
        ERTQNode *node = &mNodes[index];
        mFreeList = *(u16 *)node;
        return index;
    }
    // Name ours: an accessor taking an int, as in ERTQuantize4D.
    const EVec3 &GetPaletteColor(int index) const { return mPalette[index]; }

    // PS2 has the next three as functions and also inlines them into their larger callers.
    ERTQNode *InitializeNodeInline(u8 childIndex, u32 level, ERTQNode *parent, const EVec3 &center)
    {
        u16 index = AllocNode();
        ERTQNode *node = IndexToNode(index);
        mNodeCount++;
        node->mParent = NodeToIndex(parent);
        for (int i = 0; i < 8; i++)
            node->mChildren[i] = 0;
        node->mChildIndex = childIndex;
        node->mLevel = level;
        node->mChildMask = 0;
        node->mCenter = center;
        node->mError = 0;
        node->mPixelCount = 0;
        node->mSum = EVec3(0.0f);
        return node;
    }
    void FlushAddInline(ERTQCacheNode &entry)
    {
        u8 pixel[3];
        EVec3 yuv;
        pixel[0] = entry.mColor;
        pixel[1] = entry.mColor >> 8;
        pixel[2] = entry.mColor >> 16;
        TransformToYuv(pixel, yuv);
        Classify(yuv, entry.mCount);
    }
    // Wii: gives a node's pixels and colour sum to its parent and frees it.
    void PruneChildInline(ERTQNode *node)
    {
        ERTQNode *parent = IndexToNode(node->mParent);
        parent->mChildMask &= ~(1 << node->mChildIndex);
        parent->mChildren[node->mChildIndex] = 0;
        parent->mPixelCount += node->mPixelCount;
        parent->mSum += node->mSum;
        mNodeCount--;
        FreeNode(NodeToIndex(node));
    }
};

#endif
