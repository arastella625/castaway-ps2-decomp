#include "base/core/engine/dependencies/ERTQuantize4D.h"
#include "base/core/engine/dependencies/EAHeap.h"

// Wii: ERTQuantize4D (base/core/engine/dependencies). Bodies from the Wii's, which keep the
// node helpers (IndexToNode, NodeToIndex, FreeNode) that PS2 inlines.

ERTQuantize4D::ERTQuantize4D()
{
    mFreeList = 1;
    mState = 0;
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
    root->mError = 0xFFFFFFFF;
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

void ERTQuantize4D::PruneChild(ERTQ4Node *node)
{
    PruneChildInline(node);
}

int ERTQuantize4D::GetPaletteSize()
{
    return mPaletteSize;
}

// Both builds return 0 to 255, and 0 or 255 outside it. Name ours.
static inline f32 ClampColor(f32 v)
{
    return v >= 0.0f ? v <? 255.0f : 0.0f;
}

static inline u8 ColorToByte(f32 v)
{
    if (v >= 0.0f) {
        if (v <= 255.0f)
            return (int)v;
        return 255;
    }
    return 0;
}

// Wii: sizes the node pool from the memory allowed, links the free list and builds the two
// colour matrices.
bool ERTQuantize4D::Init(u32 maxColors, u32 maxBytes, void *(*alloc)(u32), void (*free)(void *),
                         bool useYuva)
{
    Deallocate();
    if (alloc && free) {
        mAlloc = alloc;
        mFree = free;
    } else {
        mAlloc = DefaultAlloc;
        mFree = DefaultFree;
    }
    mMaxColors = maxColors <= 256 ? maxColors : 256;
    mMaxNodes = maxBytes / sizeof(ERTQ4Node) - 1;
    mNodes = (ERTQ4Node *)mAlloc(mMaxNodes * sizeof(ERTQ4Node));
    if (!mNodes)
        return false;
    mFreeList = 1;
    for (u16 i = 1; i < mMaxNodes; i++) {
        ERTQ4Node *node = &mNodes[i];
        *(u16 *)node = i < mMaxNodes - 1 ? i + 1 : 0;
    }
    mNodeCount = 0;
    mToYuva.Id();
    mToYuva.m[0][0] = 0.299f;
    mToYuva.m[1][0] = 0.587f;
    mToYuva.m[2][0] = 0.114f;
    mToYuva.m[0][1] = -0.1474f;
    mToYuva.m[1][1] = -0.2895f;
    mToYuva.m[2][1] = 0.4369f;
    mToYuva.m[0][2] = 0.615f;
    mToYuva.m[1][2] = -0.515f;
    mToYuva.m[2][2] = -0.1f;
    EVec4 offset;
    offset.x = 0.0f;
    offset.y = 127.5f;
    offset.z = 127.5f;
    offset.w = 0.0f;
    EVec4 scale;
    scale.x = 1.0f;
    scale.y = 1.0f / 3.0f;
    scale.z = 1.0f / 3.0f;
    scale.w = 1.0f;
    mToYuva.PostTranslate(offset);
    mToYuva.PostScale(scale);
    mFromYuva.Invert(mToYuva);
    InitializeCube();
    for (int j = 0; j < 511; j++)
        mCache[j].mCount = 0;
    mUseYuva = useYuva;
    mState = 1;
    return true;
}

ERTQ4Node *ERTQuantize4D::InitializeNode(u8 childIndex, u32 level, ERTQ4Node *parent, const EVec4 &color)
{
    u16 index = AllocNode();
    ERTQ4Node *node = IndexToNode(index);
    mNodeCount++;
    node->mParent = NodeToIndex(parent);
    for (int i = 0; i < 16; i++)
        node->mChildren[i] = 0;
    node->mChildIndex = childIndex;
    node->mLevel = level;
    node->mChildMask = 0;
    node->mCenter.Set(color);
    node->mError = 0;
    node->mPixelCount = 0;
    for (int j = 0; j < 4; j++)
        ColorChannel(node->mSum, j) = 0.0f;
    return node;
}

void ERTQuantize4D::TransformToYuva(u8 *pixel, EVec4 &out)
{
    if (mUseYuva) {
        EVec3 rgb(pixel[0], pixel[1], pixel[2]);
        EVec3 yuv = rgb * mToYuva;
        out.x = yuv.x;
        out.y = yuv.y;
        out.z = yuv.z;
        // BUG: also clamps out.w, which isn't set yet.
        for (int i = 0; i < 4; i++)
            (&out.x)[i] = ClampColor((&out.x)[i]);
    } else {
        out.x = pixel[0];
        out.y = pixel[1];
        out.z = pixel[2];
    }
    out.w = pixel[3] * 0.25f;
}

void ERTQuantize4D::TransformFromYuva(const EVec4 &color, u8 *pixel)
{
    if (mUseYuva) {
        EVec3 yuv(color.x, color.y, color.z);
        EVec3 rgb = yuv * mFromYuva;
        for (int i = 0; i < 3; i++)
            (&rgb.x)[i] = ClampColor((&rgb.x)[i]);
        pixel[0] = (int)rgb.x;
        pixel[1] = (int)rgb.y;
        pixel[2] = (int)rgb.z;
    } else {
        pixel[0] = ColorToByte(color.x);
        pixel[1] = ColorToByte(color.y);
        pixel[2] = ColorToByte(color.z);
    }
    pixel[3] = ColorToByte(color.w * 4.0f);
}

// Wii: flushes the cache, folds nodes until few enough colours are left, then numbers them.
void ERTQuantize4D::Compute()
{
    for (int i = 0; i < 511; i++) {
        if (mCache[i].mCount)
            FlushAddInline(mCache[i]);
        mCache[i].mCount = -1;
    }
    Reduction();
    mPaletteSize = 0;
    MColormap(IndexToNode(mRoot));
    mState = 2;
}

void ERTQuantize4D::Reduction()
{
    if (mPaletteSize > mMaxColors) {
        mNextThreshold = 1;
        while (mPaletteSize > mMaxColors) {
            mThreshold = mNextThreshold;
            mNextThreshold = 0xFFFFFFFF;
            mPaletteSize = 0;
            Reduce(IndexToNode(mRoot));
        }
    }
}

// Wii: depth first; counts the nodes that hold pixels and folds the cheap ones.
void ERTQuantize4D::Reduce(ERTQ4Node *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 16; i++) {
            if ((node->mChildMask >> i) & 1)
                Reduce(IndexToNode(node->mChildren[i]));
        }
    }
    if (node->mPixelCount)
        mPaletteSize++;
    if (node->mError < mNextThreshold && node->mError > mThreshold)
        mNextThreshold = node->mError;
    if (node->mError <= mThreshold)
        PruneChildInline(node);
}

// Wii: gives each node that holds pixels a palette entry, the average of its colours.
void ERTQuantize4D::MColormap(ERTQ4Node *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 16; i++) {
            if ((node->mChildMask >> i) & 1)
                MColormap(IndexToNode(node->mChildren[i]));
        }
    }
    if (node->mPixelCount) {
        f32 count = node->mPixelCount;
        for (int i = 0; i < 4; i++)
            ColorChannel(mPalette[mPaletteSize], i) = ColorChannel(node->mSum, i) / count;
        node->mPaletteIndex = mPaletteSize++;
    }
}

void ERTQuantize4D::GetPaletteEntry(int index, u8 *pixel)
{
    TransformFromYuva(GetPaletteColor(index), pixel);
}

#ifdef NON_MATCHING
// 0x3BC878: 212 of 230 words line up. The four conversions in fixed.Set take other float
// registers and the last loop forms its two addresses in the other order; the game also has 2
// nops before its div.s. Tried: one i for both loops (this one, the closest) or one each, float
// temporaries for the conversions, pointers for the last loop's two vectors, fixed declared
// before node, no weight local, and from declared before center.
// Wii: walks from the root to the deepest level, making the nodes a colour needs, and adds the
// colour to the last one. Folds the deepest level first while the pool is nearly full.
void ERTQuantize4D::Classify(const EVec4 &color, int count)
{
    while (mNodeCount >= mMaxNodes - 10) {
        PruneLevel(IndexToNode(mRoot));
        mDepth--;
    }
    ERTQ4Node *node = IndexToNode(mRoot);
    int i;
    ERTQ4FixedColor fixed;
    fixed.Set(color);
    for (u32 level = 1; level <= mDepth; level++) {
        u8 index = (fixed.x > node->mCenter.x ? 1 : 0) | (fixed.y > node->mCenter.y ? 2 : 0) |
                   (fixed.z > node->mCenter.z ? 4 : 0) | (fixed.w > node->mCenter.w ? 8 : 0);
        if (!node->mChildren[index]) {
            node->mChildMask |= 1 << index;
            EVec4 center;
            EVec4 from;
            f32 half = 255.996994f / (1 << level);
            node->mCenter.Get(from);
            for (i = 0; i < 4; i++)
                ColorChannel(center, i) = (index & (1 << i)) == 0 ? ColorChannel(from, i) - half
                                                                  : ColorChannel(from, i) + half;
            u16 child = NodeToIndex(InitializeNode(index, level, node, center));
            node->mChildren[index] = child;
            if (!child)
                return;
            if (level == mDepth)
                mPaletteSize++;
        }
        node = IndexToNode(node->mChildren[index]);
        node->mError += count << mShifts[level];
    }
    node->mPixelCount += count;
    f32 weight = count;
    for (i = 0; i < 4; i++)
        ColorChannel(node->mSum, i) += (&color.x)[i] * weight;
}
#endif

static inline f32 DistanceSquared(const EVec4 &a, const EVec4 &b)
{
    EVec4 d(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
    return d.x * d.x + d.y * d.y + d.z * d.z + d.w * d.w;
}

// Wii: 16 colours or fewer are compared one by one; otherwise the search starts from the parent
// of the deepest node the colour falls in. The answer is kept in the pixel cache.
int ERTQuantize4D::GetClosestColor(u8 *pixel)
{
    u32 color = pixel[0] | (pixel[1] << 8) | (pixel[2] << 16) | (pixel[3] << 24);
    ERTQ4CacheNode *entry = &mCache[color % 511];
    if (entry->mColor != color || entry->mCount == -1) {
        EVec4 yuva;
        TransformToYuva(pixel, yuva);
        if (mPaletteSize <= 16) {
            f32 best = DistanceSquared(mPalette[0], yuva);
            int bestIndex = 0;
            for (u32 i = 1; i < mPaletteSize; i++) {
                f32 distance = DistanceSquared(mPalette[i], yuva);
                if (distance < best) {
                    best = distance;
                    bestIndex = i;
                }
            }
            mClosestIndex = bestIndex;
        } else {
            ERTQ4Node *root = IndexToNode(mRoot);
            ERTQ4FixedColor fixed;
            fixed.Set(yuva);
            ERTQ4Node *node = FindNode(root, fixed);
            mClosestTarget = yuva;
            mClosestDistance = kMaxDistance;
            ClosestColor(IndexToNode(node->mParent));
        }
        entry->mColor = color;
        entry->mCount = mClosestIndex;
    }
    return entry->mCount;
}

// Wii: every palette entry under a node against mClosestTarget.
void ERTQuantize4D::ClosestColor(ERTQ4Node *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 16; i++) {
            if ((node->mChildMask >> i) & 1)
                ClosestColor(IndexToNode(node->mChildren[i]));
        }
    }
    if (node->mPixelCount) {
        f32 distance = DistanceSquared(GetPaletteColor(node->mPaletteIndex), mClosestTarget);
        if (distance < mClosestDistance) {
            mClosestDistance = distance;
            mClosestIndex = node->mPaletteIndex;
        }
    }
}
