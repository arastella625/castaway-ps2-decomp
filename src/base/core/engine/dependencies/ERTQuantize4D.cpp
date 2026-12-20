#include "base/core/engine/dependencies/ERTQuantize4D.h"
#include "base/core/engine/dependencies/EAHeap.h"

// Wii: ERTQuantize4D (base/core/engine/dependencies). Bodies from the Wii's, which keep the
// node helpers (IndexToNode, NodeToIndex, FreeNode) that PS2 inlines.

ERTQuantize4D::ERTQuantize4D()
{
    mFreeList = 1;
    field_0x100c = 0;
    mNodes = 0;
}

ERTQuantize4D::~ERTQuantize4D()
{
    Deallocate();
}

void ERTQuantize4D::Deallocate()
{
    if (mNodes) {
        mFree(mNodes);
        mNodes = 0;
    }
    mFreeList = 1;
}

void *ERTQuantize4D::DefaultAlloc(u32 size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void ERTQuantize4D::DefaultFree(void *block)
{
    MainHeap()->Free(block);
}

// Wii: the tree is ten levels deep; each level's shift counts down from the width of a u32 (32
// bits, so 40 - 32 = 8 at the root) and stops at 0. The root sits at the middle of the colour
// cube.
void ERTQuantize4D::InitializeCube()
{
    mDepth = 10;
    u32 bits = 0xFFFFFFFF;
    u32 shift = 40;
    while (bits) {
        bits >>= 1;
        shift--;
    }
    u32 i;
    for (i = 0; i <= mDepth; i++) {
        mShifts[i] = shift;
        if (shift)
            shift--;
    }
    EVec4 centre(255.996994f);
    ERTQ4Node *root = InitializeNode(0, 0, 0, centre);
    mRoot = NodeToIndex(root);
    root->mParent = mRoot;
    root->field_0x10 = 0xFFFFFFFF;
    mPaletteSize = 0;
}

// Wii: a colour that repeats only bumps its cache slot; a different one pushes the slot's
// colour into the tree first.
void ERTQuantize4D::AddPixel(u8 *pixel)
{
    u32 color = pixel[0] | (pixel[1] << 8) | (pixel[2] << 16) | (pixel[3] << 24);
    ERTQ4CacheNode *entry = &mCache[color % 511];
    if (entry->mColor == color) {
        entry->mCount++;
    } else {
        if (entry->mCount)
            FlushAdd(*entry);
        entry->mColor = color;
        entry->mCount = 1;
    }
}

void ERTQuantize4D::FlushAdd(ERTQ4CacheNode &entry)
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

// Wii: depth first, folds every node on the deepest level into its parent.
void ERTQuantize4D::PruneLevel(ERTQ4Node *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 16; i++) {
            if ((node->mChildMask >> i) & 1)
                PruneLevel(IndexToNode(node->mChildren[i]));
        }
    }
    if (node->mLevel == mDepth)
        PruneChild(node);
}

// Wii: gives a node's pixels and colour sum to its parent and frees it.
void ERTQuantize4D::PruneChild(ERTQ4Node *node)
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

int ERTQuantize4D::GetPaletteSize()
{
    return mPaletteSize;
}
