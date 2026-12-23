#include "base/core/engine/dependencies/ERTQuantize.h"
#include "base/core/engine/dependencies/EAHeap.h"

// Wii: ERTQuantize (base/core/engine/dependencies), ERTQuantize4D without the alpha channel.
// The comments there say what each step does; these say where the two differ.

ERTQuantize::ERTQuantize()
{
    mFreeList = 1;
    mState = 0;
    mNodes = 0;
}

ERTQuantize::~ERTQuantize()
{
    Deallocate();
}

void ERTQuantize::Deallocate()
{
    if (mNodes) {
        mFree(mNodes);
        mNodes = 0;
    }
    mFreeList = 1;
}

void *ERTQuantize::DefaultAlloc(u32 size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void ERTQuantize::DefaultFree(void *block)
{
    MainHeap()->Free(block);
}

void ERTQuantize::InitializeCube()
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
    EVec3 centre(256.0f);
    ERTQNode *root = InitializeNode(0, 0, 0, centre);
    mRoot = NodeToIndex(root);
    root->mParent = mRoot;
    root->mError = 0xFFFFFFFF;
    mPaletteSize = 0;
}

ERTQNode *ERTQuantize::InitializeNode(u8 childIndex, u32 level, ERTQNode *parent, const EVec3 &center)
{
    return InitializeNodeInline(childIndex, level, parent, center);
}

void ERTQuantize::AddPixel(u8 *pixel)
{
    u32 color = pixel[0] | (pixel[1] << 8) | (pixel[2] << 16);
    ERTQCacheNode *entry = &mCache[color % 511];
    if (entry->mColor == color) {
        entry->mCount++;
    } else {
        if (entry->mCount)
            FlushAdd(*entry);
        entry->mColor = color;
        entry->mCount = 1;
    }
}

void ERTQuantize::FlushAdd(ERTQCacheNode &entry)
{
    u8 pixel[3];
    EVec3 yuv;
    pixel[0] = entry.mColor;
    pixel[1] = entry.mColor >> 8;
    pixel[2] = entry.mColor >> 16;
    TransformToYuv(pixel, yuv);
    Classify(yuv, entry.mCount);
}

void ERTQuantize::PruneLevel(ERTQNode *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 8; i++) {
            if ((node->mChildMask >> i) & 1)
                PruneLevel(IndexToNode(node->mChildren[i]));
        }
    }
    if (node->mLevel == mDepth)
        PruneChild(node);
}

void ERTQuantize::PruneChild(ERTQNode *node)
{
    PruneChildInline(node);
}

void ERTQuantize::Compute()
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

void ERTQuantize::Reduction()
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

#ifdef NON_MATCHING
// 0x3BEC70: all 83 words are here in the game's order; the game has 2 nops more before its
// div.s, which the assembler filter doesn't add yet (HANDOFF.md, float division).
void ERTQuantize::MColormap(ERTQNode *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 8; i++) {
            if ((node->mChildMask >> i) & 1)
                MColormap(IndexToNode(node->mChildren[i]));
        }
    }
    if (node->mPixelCount) {
        EVec3 average = node->mSum * (1.0f / node->mPixelCount);
        mPalette[mPaletteSize] = average;
        node->mPaletteIndex = mPaletteSize++;
    }
}
#endif

int ERTQuantize::GetPaletteSize()
{
    return mPaletteSize;
}

int ERTQuantize::GetFullPaletteSize()
{
    return mMaxColors;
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

// Black for an index past the end; ERTQuantize4D doesn't check.
void ERTQuantize::GetPaletteEntry(int index, u8 *pixel)
{
    if (index < (int)mPaletteSize) {
        TransformFromYuv(mPalette[index], pixel);
    } else {
        pixel[0] = 0;
        pixel[1] = 0;
        pixel[2] = 0;
    }
}

bool ERTQuantize::Init(u32 maxColors, u32 maxBytes, void *(*alloc)(u32), void (*free)(void *),
                         bool useYuv)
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
    mMaxNodes = maxBytes / sizeof(ERTQNode) - 1;
    mNodes = (ERTQNode *)mAlloc(mMaxNodes * sizeof(ERTQNode));
    if (!mNodes)
        return false;
    mFreeList = 1;
    for (u16 i = 1; i < mMaxNodes; i++) {
        ERTQNode *node = &mNodes[i];
        *(u16 *)node = i < mMaxNodes - 1 ? i + 1 : 0;
    }
    mNodeCount = 0;
    mToYuv.Id();
    mToYuv.m[0][0] = 0.299f;
    mToYuv.m[1][0] = 0.587f;
    mToYuv.m[2][0] = 0.114f;
    mToYuv.m[0][1] = -0.1474f;
    mToYuv.m[1][1] = -0.2895f;
    mToYuv.m[2][1] = 0.4369f;
    mToYuv.m[0][2] = 0.615f;
    mToYuv.m[1][2] = -0.515f;
    mToYuv.m[2][2] = -0.1f;
    EVec3 offset;
    offset.x = 0.0f;
    offset.y = 127.5f;
    offset.z = 127.5f;
    EVec3 scale;
    scale.x = 1.0f;
    scale.y = 1.0f / 3.0f;
    scale.z = 1.0f / 3.0f;
    mToYuv.PostTranslate(offset);
    mToYuv.PostScale(scale);
    mFromYuv.Invert(mToYuv);
    InitializeCube();
    for (int j = 0; j < 511; j++)
        mCache[j].mCount = 0;
    mUseYuv = useYuv;
    mState = 1;
    return true;
}

void ERTQuantize::TransformToYuv(u8 *pixel, EVec3 &out)
{
    if (mUseYuv) {
        EVec3 rgb(pixel[0], pixel[1], pixel[2]);
        out = rgb * mToYuv;
        for (int i = 0; i < 3; i++)
            (&out.x)[i] = ClampColor((&out.x)[i]);
    } else {
        out.x = pixel[0];
        out.y = pixel[1];
        out.z = pixel[2];
    }
}

void ERTQuantize::TransformFromYuv(const EVec3 &color, u8 *pixel)
{
    if (mUseYuv) {
        EVec3 rgb = color * mFromYuv;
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
}

#ifdef NON_MATCHING
// 0x3BB890: all 233 words are here in the game's order; the game has 2 nops more before its
// div.s, as in MColormap.
void ERTQuantize::Classify(const EVec3 &color, int count)
{
    while (mNodeCount >= mMaxNodes - 10) {
        PruneLevel(IndexToNode(mRoot));
        mDepth--;
    }
    ERTQNode *node = IndexToNode(mRoot);
    for (u32 level = 1; level <= mDepth; level++) {
        u8 index = (color.x > node->mCenter.x ? 1 : 0) | (color.y > node->mCenter.y ? 2 : 0) |
                   (color.z > node->mCenter.z ? 4 : 0);
        if (!node->mChildren[index]) {
            node->mChildMask |= 1 << index;
            EVec3 center;
            f32 half = 256.0f / (1 << level);
            for (int i = 0; i < 3; i++)
                (&center.x)[i] = (index & (1 << i)) == 0 ? (&node->mCenter.x)[i] - half
                                                          : (&node->mCenter.x)[i] + half;
            u16 child = NodeToIndex(InitializeNodeInline(index, level, node, center));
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
    node->mSum += color * count;
}
#endif

void ERTQuantize::Reduce(ERTQNode *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 8; i++) {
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

static inline f32 DistanceSquared(const EVec3 &a, const EVec3 &b)
{
    EVec3 d(a.x - b.x, a.y - b.y, a.z - b.z);
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

int ERTQuantize::GetClosestColor(u8 *pixel)
{
    u32 color = pixel[0] | (pixel[1] << 8) | (pixel[2] << 16);
    ERTQCacheNode *entry = &mCache[color % 511];
    if (entry->mColor != color || entry->mCount == -1) {
        EVec3 yuv;
        TransformToYuv(pixel, yuv);
        if (mPaletteSize <= 16) {
            f32 best = DistanceSquared(mPalette[0], yuv);
            int bestIndex = 0;
            for (u32 i = 1; i < mPaletteSize; i++) {
                f32 distance = DistanceSquared(mPalette[i], yuv);
                if (distance < best) {
                    best = distance;
                    bestIndex = i;
                }
            }
            mClosestIndex = bestIndex;
        } else {
            ERTQNode *root = IndexToNode(mRoot);
            ERTQNode *node = root;
            while (1) {
                int index = node->GetChildIndex(yuv);
                if (!((node->mChildMask >> index) & 1))
                    goto found;
                node = IndexToNode(node->mChildren[index]);
            }
        found:

            mClosestTarget = yuv;
            mClosestDistance = kMaxDistanceRgb;
            ClosestColor(IndexToNode(node->mParent));
        }
        entry->mColor = color;
        entry->mCount = mClosestIndex;
    }
    return entry->mCount;
}

void ERTQuantize::ClosestColor(ERTQNode *node)
{
    if (node->mChildMask) {
        for (u32 i = 0; i < 8; i++) {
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
