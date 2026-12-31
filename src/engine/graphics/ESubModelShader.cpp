#include "engine/graphics/ESubModel.h"
#include "common/EVecMath.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/EPS2RC.h"
#include "base/core/EFile.h"
#include "engine/graphics/EInstance.h"
#include "engine/resource/ERModel.h"

inline ESMSStrip::ESMSStrip()
    : mPositions(0), field_0x4(0), field_0x8(0), field_0xc(0), field_0x10(0), field_0x14(0), field_0x18(0)
{
    mMorphDeltas[0] = 0;
    mMorphDeltas[1] = 0;
    mMorphDeltas[2] = 0;
    mMorphDeltas[3] = 0;
    mVertexCount = 0;
    mIndexCount = 0;
    field_0x3c = 0;
    mBones[0] = 0xff;
    mBones[1] = 0xff;
    mBones[2] = 0xff;
    mBones[3] = 0xff;
    field_0x44 = 0;
    mNumBones = 0;
    field_0x46 = 0;
    field_0x48 = 0;
    field_0x4c = 0;
}

ESubModelShader::ESubModelShader()
{
    EVec3 zero(0.0f);
    field_0x50 = field_0x5c = zero;
    mMipMapBias = 1.0f;
    mDL = 0;
    mShader = 0;
    mFlags = 0;
    mShaderId = 0;
    field_0x28 = 0;
    mUserTargets = 0;
    mNumUserTargets = 0;
    mBrowseTargets = 0;
    mNumBrowseTargets = 0;
    mLattices = 0;
    mNumLattices = 0;
    field_0x4 = 0;
    field_0x68 = 0;
    field_0x6c = -1;
    field_0x70 = 0.0f;
    field_0x74 = 0.0f;
    field_0x78 = EVec2(0.0f);
    mIndex = -1;
}

// `a` keeps what the strip needs to be drawn again: the positions and the indices.
void ESubModelShader::DeallocateStripData(ESMSStrip *strip, bool a)
{
    if (strip->field_0x3c) {
        MainHeap()->Free(strip->field_0x3c);
        strip->field_0x3c = 0;
    }
    if (strip->field_0x4)
        _modelman.Free(strip->field_0x4);
    if (strip->field_0x8)
        _modelman.Free(strip->field_0x8);
    if (strip->field_0xc)
        _modelman.Free(strip->field_0xc);
    if (strip->field_0x10)
        _modelman.Free(strip->field_0x10);
    if (!a) {
        if (strip->field_0x14)
            _modelman.Free(strip->field_0x14);
        strip->field_0x14 = 0;
        if (strip->field_0x18)
            _modelman.Free(strip->field_0x18);
        strip->field_0x18 = 0;
        if (strip->mPositions)
            _modelman.Free(strip->mPositions);
        strip->mPositions = 0;
    }
    for (int i = 0; i < 4; i++) {
        if (strip->mMorphDeltas[i])
            _modelman.Free(strip->mMorphDeltas[i]);
        strip->mMorphDeltas[i] = 0;
    }
    strip->field_0x4 = 0;
    strip->field_0x8 = 0;
    strip->field_0xc = 0;
    strip->field_0x10 = 0;
}

// Our name.
static inline void *AllocStripData(int size)
{
    return _modelman.Alloc(size, 16);
}

// A weighted strip's vertex flags: the low two bits move up by two. Our names.
static inline void FixPositionFlags16(ESMSStrip *strip, bool weighted)
{
    for (u32 i = 0; i < strip->mVertexCount; i++) {
        ESMSPosition16 *position = (ESMSPosition16 *)(i * sizeof(ESMSPosition16) + (u32)strip->mPositions);
        u16 value = position->mFlags;
        if (weighted)
            value = (value & 0x8000) | ((value & 3) << 2);
        position->mFlags = value;
    }
}

static inline void FixPositionFlags32(ESMSStrip *strip, bool weighted)
{
    for (u32 i = 0; i < strip->mVertexCount; i++) {
        ESMSPosition32 *position = (ESMSPosition32 *)(i * sizeof(ESMSPosition32) + (u32)strip->mPositions);
        u32 value = position->mFlags;
        if (weighted)
            value = (value & 0x8000) | ((value & 3) << 2);
        position->mFlags = value;
    }
}

void ESubModelShader::ReadPositions(EFile *file, ESMSStrip *strip, bool weighted)
{
    if (mFlags & 0x10) {
        strip->mPositions = (s16 *)AllocStripData(strip->mVertexCount * 8);
        file->Read(strip->mPositions, strip->mVertexCount * 8);
        FixPositionFlags16(strip, weighted);
    } else {
        strip->mPositions = (s16 *)AllocStripData(strip->mVertexCount * 16);
        file->Read(strip->mPositions, strip->mVertexCount * 16);
        FixPositionFlags32(strip, weighted);
    }
}

int ESubModelShader::ReadPositions(u8 *buffer, ESMSStrip *strip, bool weighted)
{
    u8 *start = buffer;
    if (mFlags & 0x10) {
        strip->mPositions = (s16 *)AllocStripData(strip->mVertexCount * 8);
        int size = strip->mVertexCount * 8;
        memcpy(strip->mPositions, buffer, size);
        buffer += size;
        FixPositionFlags16(strip, weighted);
    } else {
        strip->mPositions = (s16 *)AllocStripData(strip->mVertexCount * 16);
        int size = strip->mVertexCount * 16;
        memcpy(strip->mPositions, buffer, size);
        buffer += size;
        FixPositionFlags32(strip, weighted);
    }
    return buffer - start;
}

// Three bytes to a normal in the old files, four in memory.
void ESubModelShader::ReadNormalsOld(EFile *file, ESMSStrip *strip)
{
    if (mFlags & 8) {
        strip->field_0x8 = AllocStripData(strip->mVertexCount * 4);
        for (u32 i = 0; i < strip->mVertexCount; i++) {
            ESMSNormal normal;
            file->Read(&normal, 3);
            normal.w = 0x7f;
            ((ESMSNormal *)strip->field_0x8)[i].x = normal.x;
            ((ESMSNormal *)strip->field_0x8)[i].y = normal.y;
            ((ESMSNormal *)strip->field_0x8)[i].z = normal.z;
            ((ESMSNormal *)strip->field_0x8)[i].w = normal.w;
        }
    }
}

// Lists the bones that have a weight in the strip. Our name.
static inline void FindBones(ESMSStrip *strip)
{
    if (strip->mNumBones == 0) {
        bool used[4];
        memset(used, 0, sizeof(used));
        for (u32 i = 0; i < strip->mVertexCount; i++) {
            u8 *weights = &((u8 *)strip->field_0x10)[i * 4];
            used[0] |= weights[0] != 0;
            used[1] |= weights[1] != 0;
            used[2] |= weights[2] != 0;
            used[3] |= weights[3] != 0;
        }
        for (int j = 0; j < 4; j++) {
            if (used[j]) {
                strip->mBones[strip->mNumBones] = j;
                strip->mNumBones++;
            }
        }
    }
}

void ESubModelShader::ReadWeights(EFile *file, ESMSStrip *strip, bool weighted)
{
    if (weighted) {
        strip->field_0x10 = AllocStripData(strip->mVertexCount * 4);
        file->Read(strip->field_0x10, strip->mVertexCount * 4);
        FindBones(strip);
    }
}

int ESubModelShader::ReadWeights(u8 *buffer, ESMSStrip *strip, bool weighted)
{
    u8 *start = buffer;
    if (weighted) {
        strip->field_0x10 = AllocStripData(strip->mVertexCount * 4);
        int size = strip->mVertexCount * 4;
        memcpy(strip->field_0x10, buffer, size);
        buffer += size;
        FindBones(strip);
    }
    return buffer - start;
}

// Our name. The file has each vertex's deltas as a row; the four blocks want them as columns.
static inline void TransposeDeltas(ESMSStrip *strip, int count)
{
    for (int i = 0; i < count; i += 4) {
        s16 value;
        value = strip->mMorphDeltas[0][i + 1];
        strip->mMorphDeltas[0][i + 1] = strip->mMorphDeltas[1][i];
        strip->mMorphDeltas[1][i] = value;
        value = strip->mMorphDeltas[0][i + 2];
        strip->mMorphDeltas[0][i + 2] = strip->mMorphDeltas[2][i];
        strip->mMorphDeltas[2][i] = value;
        value = strip->mMorphDeltas[0][i + 3];
        strip->mMorphDeltas[0][i + 3] = strip->mMorphDeltas[3][i];
        strip->mMorphDeltas[3][i] = value;
        value = strip->mMorphDeltas[1][i + 2];
        strip->mMorphDeltas[1][i + 2] = strip->mMorphDeltas[2][i + 1];
        strip->mMorphDeltas[2][i + 1] = value;
        value = strip->mMorphDeltas[1][i + 3];
        strip->mMorphDeltas[1][i + 3] = strip->mMorphDeltas[3][i + 1];
        strip->mMorphDeltas[3][i + 1] = value;
        value = strip->mMorphDeltas[2][i + 3];
        strip->mMorphDeltas[2][i + 3] = strip->mMorphDeltas[3][i + 2];
        strip->mMorphDeltas[3][i + 2] = value;
    }
}

void ESubModelShader::ReadMorphDeltas(EFile *file, ESMSStrip *strip)
{
    int count = strip->mVertexCount * 4;
    int size = strip->mVertexCount * 8;
    for (int i = 0; i < 4; i++) {
        strip->mMorphDeltas[i] = (s16 *)AllocStripData(size);
        file->Read(strip->mMorphDeltas[i], size);
    }
    TransposeDeltas(strip, count);
}

int ESubModelShader::ReadMorphDeltas(u8 *buffer, ESMSStrip *strip)
{
    u8 *start = buffer;
    int count = strip->mVertexCount * 4;
    int size = strip->mVertexCount * 8;
    for (int i = 0; i < 4; i++) {
        strip->mMorphDeltas[i] = (s16 *)AllocStripData(size);
        memcpy(strip->mMorphDeltas[i], buffer, size);
        buffer += size;
    }
    int used = buffer - start;
    TransposeDeltas(strip, count);
    return used;
}

int ESubModelShader::ReadIndices(EFile *file, ESMSStrip *strip, int version)
{
    int count = strip->mVertexCount;
    if (mFlags & 0x20) {
        u8 unused;
        file->Read(&strip->mIndexCount, 4);
        file->Read(&unused, 1);
        count = strip->mIndexCount;
        strip->field_0x14 = AllocStripData(count * 2);
        file->Read(strip->field_0x14, strip->mIndexCount * 2);
        if (version >= 0x3f) {
            strip->field_0x18 = AllocStripData(strip->mIndexCount * 2);
            file->Read(strip->field_0x18, strip->mIndexCount * 2);
        }
    } else {
        strip->mIndexCount = 0;
    }
    return count;
}

// A list of steps: 0 reads a strip's vertices and goes on to the next, 1 gives the strip a bone,
// 2 marks the strip and starts weighted ones, 3 undoes both, 4 and 5 change the weights alone,
// and 6 ends the list.
void ESubModelShader::Read(EFile *file, int version)
{
    DeallocateDisplayList(true);
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
    FreeStripResource(false);
    FreeMorphStripResource();
    FreeLatticeResource();
    file->Read(&mFlags, 4);
    u32 shaderId;
    file->Read(&shaderId, 4);
    mShader = (ERShader *)_shaderman.AddRef(shaderId, 0, 0);
    mShaderId = shaderId;
    u32 count;
    file->Read(&count, 4);
    mStrips.SetSize(count, 0);
    memset(mStrips.mData, 0, count * sizeof(ESMSStrip));
    for (u32 i = 0; i < count; i++) {
        int unused = 0;
        file->Read(&unused, 1);
    }
    file->Read(&mMipMapBias, 4);
    if (version >= 0x42) {
        file->Read(&field_0x50, 12);
        file->Read(&field_0x5c, 12);
        file->Read(&field_0x68, 4);
        file->Read(&field_0x6c, 4);
        file->Read(&field_0x70, 4);
        file->Read(&field_0x74, 4);
    }
    if (version >= 0x44)
        file->Read(&field_0x78, 8);

    bool done = false;
    int numBoneSteps = 0;
    int numKindSteps = 0;
    bool weighted = false;
    int kind = 0;
    ESMSStrip *strip = 0 < count ? &mStrips[0] : 0;
    strip->field_0x46 = 0;
    u32 index = 0;
    do {
        u8 step;
        file->Read(&step, 1);
        switch (step) {
        case 0:
            file->Read(&strip->mVertexCount, 4);
            ReadPositions(file, strip, weighted);
            if (mFlags & 2) {
                int sets = mFlags & 0x40 ? 4 : 2;
                int bytes = mFlags & 0x10 ? 2 : 4;
                int size = strip->mVertexCount * sets * bytes;
                strip->field_0x4 = AllocStripData(size);
                file->Read(strip->field_0x4, size);
            }
            if (mFlags & 4) {
                strip->field_0xc = AllocStripData(strip->mVertexCount * 4);
                file->Read(strip->field_0xc, strip->mVertexCount * 4);
            }
            if (version < 0x3a) {
                ReadNormalsOld(file, strip);
            } else if (mFlags & 8) {
                strip->field_0x8 = AllocStripData(strip->mVertexCount * 4);
                for (u32 i = 0; i < strip->mVertexCount; i++)
                    file->Read(&((ESMSNormal *)strip->field_0x8)[i], 4);
            }
            ReadWeights(file, strip, weighted);
            if (version >= 0x3c && (mFlags & 0x100))
                ReadMorphDeltas(file, strip);
            strip->field_0x44 = ReadIndices(file, strip, version);
            strip->field_0x3c = 0;
            if (version >= 0x41) {
                u32 size;
                file->Read(&size, 4);
                strip->field_0x3c = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
                file->Read(strip->field_0x3c, size);
            }
            index++;
            strip = index < count ? strip + 1 : 0;
            if (strip)
                strip->field_0x46 = kind;
            break;
        case 1: {
            numBoneSteps++;
            u16 bone;
            file->Read(&bone, 2);
            u8 slot;
            file->Read(&slot, 1);
            strip->mBones[slot] = bone;
            strip->field_0x48 = 1;
            strip->mNumBones++;
            break;
        }
        case 2:
            numKindSteps++;
            kind = 1;
            if (strip)
                strip->field_0x46 = 1;
        case 4:
            weighted = true;
            break;
        case 3:
            numKindSteps++;
            kind = 0;
            if (strip)
                strip->field_0x46 = 0;
        case 5:
            weighted = false;
            break;
        case 6:
            done = true;
            break;
        }
    } while (!done);
    if (count == 1 && numBoneSteps == 0 && numKindSteps == 0)
        mFlags |= 1;
    if (mFlags & 0x200)
        mFlags |= 4;
}

// 398 of the game's 446 words line up; ours has 455. What is left starts at the normals: the game
// copies `buffer` into a second register for the loop and moves it back after, so its reader gives
// back the pointer, but written that way the frame and the saved registers change (366 line up).
// Also tried: one normals reader for both versions, the loops in the body with a local copy of the
// pointer (362), and the readers advancing `buffer` through a reference (216).
#ifdef NON_MATCHING
// Our names. The same from a block of memory; `buffer` moves on by what was read.
static inline void CopyBlock(void *to, const void *from, int size)
{
    memcpy(to, from, size);
}
#define READ_BLOCK(to, size)         \
    {                                \
        int used = size;             \
        CopyBlock(to, buffer, used); \
        buffer += used;              \
    }
static inline void SkipByte(const void *buffer)
{
    u8 unused;
    CopyBlock(&unused, buffer, 1);
}
static inline u8 *ReadTexCoordBlock(u32 flags, u8 *buffer, ESMSStrip *strip)
{
    if (flags & 2) {
        int sets = flags & 0x40 ? 4 : 2;
        int bytes = flags & 0x10 ? 2 : 4;
        int size = strip->mVertexCount * sets * bytes;
        strip->field_0x4 = AllocStripData(size);
        READ_BLOCK(strip->field_0x4, size)
    }
    return buffer;
}
static inline u8 *ReadColourBlock(u32 flags, u8 *buffer, ESMSStrip *strip)
{
    if (flags & 4) {
        strip->field_0xc = AllocStripData(strip->mVertexCount * 4);
        int size = strip->mVertexCount * 4;
        READ_BLOCK(strip->field_0xc, size)
    }
    return buffer;
}
static inline int ReadOldNormalBlock(u32 flags, u8 *buffer, ESMSStrip *strip)
{
    u8 *start = buffer;
    if (flags & 8) {
        strip->field_0x8 = AllocStripData(strip->mVertexCount * 4);
        for (u32 i = 0; i < strip->mVertexCount; i++) {
            ESMSNormal normal;
            READ_BLOCK(&normal, 3)
            normal.w = 0x7f;
            ((ESMSNormal *)strip->field_0x8)[i].x = normal.x;
            ((ESMSNormal *)strip->field_0x8)[i].y = normal.y;
            ((ESMSNormal *)strip->field_0x8)[i].z = normal.z;
            ((ESMSNormal *)strip->field_0x8)[i].w = normal.w;
        }
    }
    return buffer - start;
}
static inline int ReadNormalBlock(u32 flags, u8 *buffer, ESMSStrip *strip)
{
    u8 *start = buffer;
    if (flags & 8) {
        strip->field_0x8 = AllocStripData(strip->mVertexCount * 4);
        for (u32 i = 0; i < strip->mVertexCount; i++)
            READ_BLOCK(&((ESMSNormal *)strip->field_0x8)[i], 4)
    }
    return buffer - start;
}
static inline int ReadIndexBlock(u32 flags, u8 *buffer, ESMSStrip *strip, int version, int &used)
{
    u8 *start = buffer;
    int count = strip->mVertexCount;
    if (flags & 0x20) {
        READ_BLOCK(&strip->mIndexCount, 4)
        SkipByte(buffer);
        buffer++;
        count = strip->mIndexCount;
        strip->field_0x14 = AllocStripData(count * 2);
        int size = strip->mIndexCount * 2;
        memcpy(strip->field_0x14, buffer, size);
        buffer += size;
        if (version >= 0x3f) {
            strip->field_0x18 = AllocStripData(strip->mIndexCount * 2);
            int size2 = strip->mIndexCount * 2;
            memcpy(strip->field_0x18, buffer, size2);
            buffer += size2;
        }
    } else {
        strip->mIndexCount = 0;
    }
    used = buffer - start;
    return count;
}

int ESubModelShader::Read(u8 *buffer, int version)
{
    u8 *start = buffer;
    DeallocateDisplayList(true);
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
    FreeStripResource(false);
    FreeMorphStripResource();
    FreeLatticeResource();
    READ_BLOCK(&mFlags, 4)
    u32 shaderId;
    READ_BLOCK(&shaderId, 4)
    mShader = (ERShader *)_shaderman.AddRef(shaderId, 0, 0);
    mShaderId = shaderId;
    u32 count;
    READ_BLOCK(&count, 4)
    mStrips.SetSize(count, 0);
    memset(mStrips.mData, 0, count * sizeof(ESMSStrip));
    for (u32 i = 0; i < count; i++) {
        SkipByte(buffer);
        buffer++;
    }
    READ_BLOCK(&mMipMapBias, 4)
    if (version >= 0x42) {
        READ_BLOCK(&field_0x50, 12)
        READ_BLOCK(&field_0x5c, 12)
        READ_BLOCK(&field_0x68, 4)
        READ_BLOCK(&field_0x6c, 4)
        READ_BLOCK(&field_0x70, 4)
        READ_BLOCK(&field_0x74, 4)
    }
    if (version >= 0x44)
        READ_BLOCK(&field_0x78, 8)

    bool done = false;
    int numBoneSteps = 0;
    int numKindSteps = 0;
    bool weighted = false;
    int kind = 0;
    ESMSStrip *strip = 0 < count ? &mStrips[0] : 0;
    strip->field_0x46 = 0;
    u32 index = 0;
    do {
        u8 step;
        READ_BLOCK(&step, 1)
        switch (step) {
        case 0: {
            READ_BLOCK(&strip->mVertexCount, 4)
            buffer += ReadPositions(buffer, strip, weighted);
            buffer = ReadTexCoordBlock(mFlags, buffer, strip);
            buffer = ReadColourBlock(mFlags, buffer, strip);
            if (version < 0x3a)
                buffer += ReadOldNormalBlock(mFlags, buffer, strip);
            else
                buffer += ReadNormalBlock(mFlags, buffer, strip);
            buffer += ReadWeights(buffer, strip, weighted);
            if (version >= 0x3c && (mFlags & 0x100))
                buffer += ReadMorphDeltas(buffer, strip);
            int used;
            strip->field_0x44 = ReadIndexBlock(mFlags, buffer, strip, version, used);
            buffer += used;
            index++;
            strip = index < count ? strip + 1 : 0;
            if (strip)
                strip->field_0x46 = kind;
            break;
        }
        case 1: {
            numBoneSteps++;
            u16 bone;
            READ_BLOCK(&bone, 2)
            u8 slot;
            READ_BLOCK(&slot, 1)
            strip->mBones[slot] = bone;
            strip->field_0x48 = 1;
            strip->mNumBones++;
            break;
        }
        case 2:
            numKindSteps++;
            kind = 1;
            if (strip)
                strip->field_0x46 = 1;
        case 4:
            weighted = true;
            break;
        case 3:
            numKindSteps++;
            kind = 0;
            if (strip)
                strip->field_0x46 = 0;
        case 5:
            weighted = false;
            break;
        case 6:
            done = true;
            break;
        }
    } while (!done);
    if (count == 1 && numBoneSteps == 0 && numKindSteps == 0)
        mFlags |= 1;
    if (mFlags & 0x200)
        mFlags |= 4;
    return buffer - start;
}
#endif

// A morph strip starts as a copy of the strip, with a block of its own for the positions.
void ESubModelShader::AllocateStripsMorph()
{
    int count = mStrips.mCount;
    if (count) {
        mStripsMorph.SetSize(count, 0);
        memcpy(mStripsMorph.mData, mStrips.mData, count * sizeof(ESMSStrip));
        for (int i = 0; i < count; i++) {
            int vertices = mStrips[i].mVertexCount;
            mStripsMorph[i].mPositions = 0;
            mStripsMorph[i].field_0x3c = 0;
            if (mFlags & 0x10)
                mStripsMorph[i].mPositions = (s16 *)AllocStripData(vertices * 8);
            else
                mStripsMorph[i].mPositions = (s16 *)AllocStripData(vertices * 16);
        }
    }
}

// Finds the lattices that bend this submodel: those whose bone one of the strips' colours names.
int ESubModelShader::CreateLatticeList(TArray<BSplineVolume, TArrayERModelAllocator> *lattices)
{
    if (lattices->mCount == 0)
        return 0;
    int *list = (int *)_modelman.Alloc(lattices->mCount * 4, 16);
    if (mLattices) {
        for (int i = 0; i < mNumLattices; i++) {
            if (mLattices[i].mParameterVerts) {
                _modelman.Free(mLattices[i].mParameterVerts);
                mLattices[i].mParameterVerts = 0;
            }
        }
        _modelman.Free(mLattices);
    }
    mNumLattices = 0;
    for (int i = 0; i < lattices->mCount; i++) {
        bool found = false;
        for (int j = 0; j < mStrips.GetCount(); j++) {
            if (mStrips[j].field_0xc) {
                for (int k = 0; k < (int)mStrips[j].mVertexCount; k++) {
                    u8 *colour = &((u8 *)mStrips[j].field_0xc)[k * 4];
                    if (colour[0] != 0 && colour[0] * 2 == (*lattices)[i].mBone) {
                        found = true;
                        break;
                    }
                }
                if (found) {
                    list[mNumLattices] = i;
                    mNumLattices++;
                    break;
                }
            }
        }
    }
    if (mNumLattices == 0) {
        _modelman.Free(list);
        return 0;
    }
    mLattices = (ESMLattice *)AllocStripData(mNumLattices * sizeof(ESMLattice));
    memset(mLattices, 0, mNumLattices * sizeof(ESMLattice));
    for (int i = 0; i < mNumLattices; i++)
        mLattices[i].mVolume = &(*lattices)[list[i]];
    _modelman.Free(list);
    return 1;
}

// Counts the vertices each lattice holds, and gives it room for them.
void ESubModelShader::AllocateLatticeParameterVerts()
{
    for (int i = 0; i < mStrips.GetCount(); i++) {
        if (mStrips[i].field_0xc) {
            for (int j = 0; j < (int)mStrips[i].mVertexCount; j++) {
                if (((u8 *)mStrips[i].field_0xc)[j * 4] != 0) {
                    for (int k = 0; k < mNumLattices; k++) {
                        if (((u8 *)mStrips[i].field_0xc)[j * 4] * 2 == mLattices[k].mVolume->mBone) {
                            mLattices[k].mNumVerts++;
                            break;
                        }
                    }
                }
            }
        }
    }
    for (int i = 0; i < mNumLattices; i++) {
        if (mLattices[i].mParameterVerts) {
            _modelman.Free(mLattices[i].mParameterVerts);
            mLattices[i].mParameterVerts = 0;
        }
        if (mLattices[i].mNumVerts) {
            mLattices[i].mParameterVerts =
                (ESMLatticeVert *)AllocStripData(mLattices[i].mNumVerts * sizeof(ESMLatticeVert));
            memset(mLattices[i].mParameterVerts, 0, mLattices[i].mNumVerts * sizeof(ESMLatticeVert));
            mLattices[i].mNumVerts = 0;
        }
    }
}

inline void ESubModelShader::ResetStripsMorphInline()
{
    int count = mStripsMorph.GetCount();
    if (count) {
        for (int i = 0; i < count; i++) {
            u32 vertices = mStripsMorph[i].mVertexCount;
            if (mFlags & 0x10)
                memset(mStripsMorph[i].mPositions, 0, vertices * 8);
            else
                memset(mStripsMorph[i].mPositions, 0, vertices * 16);
        }
    }
}

// A vertex's place. A 16-bit one is in 4096ths. Our names.
static inline EVec3 GetPosition16(const s16 *position)
{
    return EVec3(position[0] * (1.0f / 4096.0f), position[1] * (1.0f / 4096.0f), position[2] * (1.0f / 4096.0f));
}
static inline EVec3 GetPosition32(const f32 *position)
{
    return EVec3(position[0], position[1], position[2]);
}

void ESubModelShader::CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator> *lattices)
{
    if (!CreateLatticeList(lattices))
        return;
    AllocateLatticeParameterVerts();
    for (int i = 0; i < mStrips.GetCount(); i++) {
        if (mStrips[i].field_0xc) {
            for (int j = 0; j < (int)mStrips[i].mVertexCount; j++) {
                if (((u8 *)mStrips[i].field_0xc)[j * 4] != 0) {
                    for (int k = 0; k < mNumLattices; k++) {
                        if (((u8 *)mStrips[i].field_0xc)[j * 4] * 2 == mLattices[k].mVolume->mBone) {
                            EVec3 position;
                            if (mFlags & 0x10) {
                                s16 *from = &mStrips[i].mPositions[j * 4];
                                mLattices[k].mParameterVerts[mLattices[k].mNumVerts].mVertex = (i << 16) | j;
                                position = GetPosition16(from);
                            } else {
                                f32 *from = &((f32 *)mStrips[i].mPositions)[j * 4];
                                mLattices[k].mParameterVerts[mLattices[k].mNumVerts].mVertex = (i << 16) | j;
                                position = GetPosition32(from);
                            }
                            mLattices[k].mParameterVerts[mLattices[k].mNumVerts].mParameter =
                                mLattices[k].mVolume->ParameterizeVert(
                                    position, mLattices[k].mParameterVerts[mLattices[k].mNumVerts].mCell);
                            mLattices[k].mNumVerts++;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (mStripsMorph.GetCount() == 0) {
        AllocateStripsMorph();
        ResetStripsMorphInline();
    }
    for (int i = 0; i < mStrips.GetCount(); i++)
        mStripsMorph[i].field_0xc = 0;
}

// Moves each vertex by as much as the lattices move it from its rest place.
void ESubModelShader::ApplyLatticesToStripsMorph()
{
    for (int i = 0; i < mNumLattices; i++) {
        for (int j = 0; j < mLattices[i].mNumVerts; j++) {
            EVec3 morphed;
            EVec3 rest;
            EVec3 bent;
            bent = mLattices[i].mVolume->GetPosition(&mLattices[i].mParameterVerts[j].mParameter,
                                                     mLattices[i].mParameterVerts[j].mCell);
            int where = mLattices[i].mParameterVerts[j].mVertex;
            int strip = where >> 16;
            int vertex = where & 0xffff;
            if (mFlags & 0x10) {
                s16 *from = &mStrips[strip].mPositions[vertex * 4];
                s16 *to = &mStripsMorph[strip].mPositions[vertex * 4];
                rest = GetPosition16(from);
                morphed = GetPosition16(to);
                morphed = morphed + (bent - rest);
                for (int k = 0; k < 3; k++)
                    to[k] = (s16)((&morphed.x)[k] * 4096.0f);
            } else {
                f32 *from = &((f32 *)mStrips[strip].mPositions)[vertex * 4];
                f32 *to = &((f32 *)mStripsMorph[strip].mPositions)[vertex * 4];
                rest = GetPosition32(from);
                morphed = GetPosition32(to);
                morphed = morphed + (bent - rest);
                for (int k = 0; k < 3; k++)
                    to[k] = (&morphed.x)[k];
            }
        }
    }
}

template <> void TArray<ESMSStrip, TArrayERModelAllocator>::SetSize(int count, int capacity)
{
    SetSizeBody(count, capacity);
}

ESubModelShader &ESubModelShader::operator=(const ESubModelShader &other)
{
    mDL = other.mDL;
    field_0x4 = other.field_0x4;
    mShader = other.mShader;
    mShaderId = other.mShaderId;
    mFlags = other.mFlags;
    mStrips.AssignBody(other.mStrips);
    field_0x20 = other.field_0x20;
    mMipMapBias = other.mMipMapBias;
    field_0x28 = other.field_0x28;
    mStripsMorph.AssignBody(other.mStripsMorph);
    mUserTargets = other.mUserTargets;
    mNumUserTargets = other.mNumUserTargets;
    mBrowseTargets = other.mBrowseTargets;
    mNumBrowseTargets = other.mNumBrowseTargets;
    mLattices = other.mLattices;
    mNumLattices = other.mNumLattices;
    field_0x50 = other.field_0x50;
    field_0x5c = other.field_0x5c;
    field_0x68 = other.field_0x68;
    field_0x6c = other.field_0x6c;
    field_0x70 = other.field_0x70;
    field_0x74 = other.field_0x74;
    field_0x78 = other.field_0x78;
    mIndex = other.mIndex;
    return *this;
}

template <> void TArray<ESubModelShader, TArrayERModelAllocator>::SetSize(int count, int capacity)
{
    SetSizeBody(count, capacity);
}

template <> TArray<ESubModelShader, TArrayERModelAllocator>::TArray()
{
    Init();
}

template <> TArray<ESMSStrip, TArrayERModelAllocator>::TArray()
{
    Init();
}

template <> void TArray<ESMSStrip, TArrayERModelAllocator>::FreeAll()
{
    Deallocate();
}

template <> TArray<ESMSStrip, TArrayERModelAllocator>::~TArray()
{
    Deallocate();
}

template <> TArray<ESubModelShader, TArrayERModelAllocator>::~TArray()
{
    Deallocate();
}

void ESubModelShader::DelRefSubResources()
{
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
}

void ESubModelShader::AddRefSubResources()
{
    if (mShaderId)
        mShader = (ERShader *)_shaderman.AddRef(mShaderId, 0, 0);
}

int ESubModelShader::TryIncrementSubResources()
{
    if (mShaderId && !_shaderman.TryIncrementResource(mShaderId, (EResource **)&mShader))
        return 0;
    return 1;
}

void ESubModelShader::Deallocate()
{
    DeallocateDisplayList(true);
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
    FreeStripResource(false);
    FreeMorphStripResource();
    FreeLatticeResource();
}

// The device says whether it may still be drawing the list, and is flushed if so.
void ESubModelShader::DeallocateDisplayList(bool flush)
{
    if (mDL) {
        bool needFlush = false;
        if (flush)
            needFlush = _pGfx->NeedFlushToDestroy(mDL);
        _pGfx->Destroy(mDL);
        mDL = 0;
        if (needFlush)
            _pGfx->Flush();
    }
}

void ESubModelShader::FreeStripResource(bool a)
{
    for (int i = 0; i < mStrips.GetCount(); i++)
        DeallocateStripData(&mStrips[i], a);
    if (!a)
        mStrips.FreeAll();
}

// A morph strip owns only its positions; the rest it shares with the strip it copies.
void ESubModelShader::FreeMorphStripResource()
{
    for (int i = 0; i < mStripsMorph.GetCount(); i++) {
        ESMSStrip *strip = &mStripsMorph[i];
        strip->field_0xc = 0;
        strip->field_0x14 = 0;
        strip->field_0x4 = 0;
        strip->field_0x10 = 0;
        strip->field_0x8 = 0;
        for (int j = 0; j < 4; j++)
            strip->mMorphDeltas[j] = 0;
        DeallocateStripData(strip, false);
    }
    mStripsMorph.FreeAll();
    MainHeap()->Free(mUserTargets);
    mUserTargets = 0;
    mNumUserTargets = 0;
    MainHeap()->Free(mBrowseTargets);
    mBrowseTargets = 0;
    mNumBrowseTargets = 0;
}

void ESubModelShader::FreeLatticeResource()
{
    if (mLattices) {
        for (int i = 0; i < mNumLattices; i++) {
            if (mLattices[i].mParameterVerts) {
                _modelman.Free(mLattices[i].mParameterVerts);
                mLattices[i].mParameterVerts = 0;
            }
        }
        _modelman.Free(mLattices);
        mLattices = 0;
    }
    mNumLattices = 0;
}

void ESubModelShader::DrawWireFrame(ERC *erc)
{
}

void ESubModelShader::AllocateMorphTargetArray(u32 browseCount, u32 regionCount)
{
    if (mUserTargets) {
        MainHeap()->Free(mUserTargets);
        mUserTargets = 0;
    }
    mNumUserTargets = regionCount * 2;
    mUserTargets = (ESubModelShader **)MainHeap()->MallocWrapper(mNumUserTargets * 4, 0);
    for (int i = 0; i < mNumUserTargets; i++)
        mUserTargets[i] = 0;
    if (mBrowseTargets) {
        MainHeap()->Free(mBrowseTargets);
        mBrowseTargets = 0;
    }
    mNumBrowseTargets = browseCount;
    mBrowseTargets = (ESubModelShader **)MainHeap()->MallocWrapper(mNumBrowseTargets * 4, 0);
    for (int j = 0; j < mNumBrowseTargets; j++)
        mBrowseTargets[j] = 0;
}

// Only a target whose strips have the same lengths can be blended in.
bool ESubModelShader::RegisterCurrentBrowseMorphTarget(ESubModelShader *target, int index)
{
    if (mStrips.mCount != target->mStrips.mCount)
        return false;
    for (int i = 0; i < mStrips.mCount; i++) {
        if (mStrips[i].mVertexCount != target->mStrips[i].mVertexCount)
            return false;
    }
    if (mStripsMorph.mCount == 0) {
        AllocateStripsMorph();
        ResetStripsMorph();
    }
    mBrowseTargets[index] = target;
    return true;
}

void ESubModelShader::UnregisterCurrentBrowseMorphTarget(int index)
{
    mBrowseTargets[index] = 0;
}

void ESubModelShader::UnregisterUserSelectedMorphTarget(int index)
{
    if (index < mNumUserTargets)
        mUserTargets[index] = 0;
}

// Moves up to two browse targets to a region's free places.
void ESubModelShader::PromoteCurrentBrowseMorphTarget(int *indices, int region)
{
    for (int i = 0; i < 2; i++) {
        int index = indices[i];
        if (index != -1 && mBrowseTargets[index] && !mUserTargets[region * 2 + i]) {
            mUserTargets[region * 2 + i] = mBrowseTargets[index];
            mBrowseTargets[index] = 0;
        }
    }
}

void ESubModelShader::ResetStripsMorph()
{
    ResetStripsMorphInline();
}

void ESubModelShader::GetMinMaxX(f32 *min, f32 *max)
{
    for (int i = 0; i < mStrips.GetCount(); i++) {
        s16 *position = mStrips[i].mPositions;
        for (u32 j = 0; j < mStrips[i].mVertexCount; j++) {
            f32 x = position[j * 4];
            if (x <= *min)
                *min = x;
            if (x >= *max)
                *max = x;
        }
    }
}

// The real function, not the compiler's abs.s.
f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

// Wii's name, a static there. Where the ray first meets the triangle's plane, if that is nearer than
// `distance` and inside the triangle: found from the two axes that see the triangle largest, as shares
// of its two sides. A one-sided triangle is missed from behind.
bool _RayTriIntersection(const EVec3 &from, const EVec3 &ray, const EVec3 &a, const EVec3 &b, const EVec3 &c,
                         f32 &distance, EVec3 &hit, bool twoSided)
{
    bool inside = false;
    EVec3 side;
    EVec3 otherSide;
    EVec3 normal;
    EVec3 point;
    side = b - a;
    otherSide = c - a;
    normal = Cross(side, otherSide);
    f32 offset = -Dot(a, normal);
    f32 slope = Dot(normal, ray);
    if (CallFabsf(slope) < 0.00001f)
        return false;
    if (!twoSided && slope > 0.0f)
        return false;
    f32 along = -(offset + Dot(normal, from)) / slope;
    if (along <= 0.0f)
        return false;
    if (along > distance)
        return false;
    point.x = from.x + ray.x * along;
    point.y = from.y + ray.y * along;
    point.z = from.z + ray.z * along;
    int i;
    int j;
    if (CallFabsf(normal.x) >= CallFabsf(normal.y) && CallFabsf(normal.x) >= CallFabsf(normal.z)) {
        i = 1;
        j = 2;
    } else if (CallFabsf(normal.y) >= CallFabsf(normal.x) && CallFabsf(normal.y) >= CallFabsf(normal.z)) {
        i = 0;
        j = 2;
    } else {
        i = 0;
        j = 1;
    }
    f32 pointI = point[i] - a[i];
    f32 pointJ = point[j] - a[j];
    f32 sideI = b[i] - a[i];
    f32 otherI = c[i] - a[i];
    f32 sideJ = b[j] - a[j];
    f32 otherJ = c[j] - a[j];
    if (CallFabsf(sideI) < 0.00001f) {
        f32 beta = pointI / otherI;
        if (beta >= 0.0f && beta <= 1.0f) {
            f32 alpha = (pointJ - beta * otherJ) / sideJ;
            inside = alpha >= 0.0f && alpha + beta <= 1.0f;
        }
    } else {
        f32 beta = (pointJ * sideI - pointI * sideJ) / (otherJ * sideI - otherI * sideJ);
        if (beta >= 0.0f && beta <= 1.0f) {
            f32 alpha = (pointI - beta * otherI) / sideI;
            inside = alpha >= 0.0f && alpha + beta <= 1.0f;
        }
    }
    if (inside) {
        distance = along;
        hit = point;
    }
    return inside;
}

// Set, strips are recorded vertex by vertex even when the model file has their packets. Our name.
extern int g_DontUsePackets; // 0x49FE34

// What Wii's CreateRCPrimitive does: records one strip.
static inline void DrawStrip(ERC *rc, ESMSStrip *strip, u32 flags, bool flagWinding)
{
    bool twoUvs = (flags & 0x40) != 0;
    if (strip->field_0x44 >= 3) {
        if (flags & 0x10) {
            if (flagWinding)
                ((EPS2ModelRC *)rc)
                    ->RecordStrip(strip->mVertexCount, strip->mPositions, (s16 *)strip->field_0x4,
                                  (u8 *)strip->field_0xc, (s8 *)strip->field_0x8, (u8 *)strip->field_0x10,
                                  strip->mMorphDeltas, true, false);
            else if (strip->field_0x3c && !g_DontUsePackets)
                ((EPS2ModelRC *)rc)
                    ->TriStripPacked(strip->field_0x3c, strip->mVertexCount, strip->mPositions,
                                     (s16 *)strip->field_0x4, (u8 *)strip->field_0xc, (s8 *)strip->field_0x8,
                                     (u8 *)strip->field_0x10, strip->mMorphDeltas, twoUvs);
            else
                rc->TriStrip(strip->mVertexCount, strip->mPositions, (s16 *)strip->field_0x4,
                             (u8 *)strip->field_0xc, (s8 *)strip->field_0x8, (u8 *)strip->field_0x10,
                             strip->mMorphDeltas, twoUvs);
        } else {
            rc->TriStrip(strip->mVertexCount, (f32 *)strip->mPositions, (f32 *)strip->field_0x4,
                         (u8 *)strip->field_0xc, (s8 *)strip->field_0x8, (u8 *)strip->field_0x10,
                         strip->mMorphDeltas, twoUvs);
        }
    }
}

// The morph strips hold offsets by now: adds the strips' own positions and records a list.
int ESubModelShader::BuildDisplayListStripsMorph()
{
    for (int i = 0; i < mStripsMorph.GetCount(); i++) {
        for (int j = 0; j < (int)mStripsMorph[i].mVertexCount; j++) {
            EVec3 rest;
            EVec3 offset;
            EVec3 morphed;
            if (mFlags & 0x10) {
                s16 *from = &mStrips[i].mPositions[j * 4];
                s16 *to = &mStripsMorph[i].mPositions[j * 4];
                rest = GetPosition16(from);
                offset = GetPosition16(to);
                morphed = rest + offset;
                for (int k = 0; k < 3; k++)
                    to[k] = (s16)((&morphed.x)[k] * 4096.0f);
                to[3] = from[3];
            } else {
                f32 *from = &((f32 *)mStrips[i].mPositions)[j * 4];
                f32 *to = &((f32 *)mStripsMorph[i].mPositions)[j * 4];
                rest = GetPosition32(from);
                offset = GetPosition32(to);
                morphed = rest + offset;
                for (int k = 0; k < 3; k++)
                    to[k] = (&morphed.x)[k];
                to[3] = from[3];
            }
        }
    }
    if (mStripsMorph.GetCount() != 0) {
        if (mDL) {
            _pGfx->Destroy(mDL);
            mDL = 0;
        }
        ERC *rc = _pGfx->Open((RCMode)1);
        rc->mName = "ESubModelShader::BuildDisplayListStripsMorph";
        for (int i = 0; i < mStripsMorph.GetCount(); i++) {
            if (mStripsMorph[i].field_0x48) {
                for (u32 j = 0; j < mStripsMorph[i].mNumBones; j++)
                    rc->ModelMatrixIndex(j, mStripsMorph[i].mBones[j]);
            }
            DrawStrip(rc, &mStripsMorph[i], mFlags, false);
        }
        mDL = _pGfx->Close(rc);
        return 1;
    }
    return 0;
}

#ifdef NON_MATCHING
// Parked: 377 of 394 words line up. The game loads mStrips' data right after each strip's call and keeps
// the copy it had when the strip is skipped, for the test of field_0x3c; ours loads it once, after they meet.
// Tried: strips named by pointer and by reference, mData in place of operator[], the test as an inline and
// with continue, DrawStrip with early returns, with a reference, and reading the flags itself.
// Records the strips as a display list. With weighByX each vertex gets bone weights from where it lies
// between minX and maxX, for a model that bends along x.
void ESubModelShader::BuildDisplayList(ESMBuildDisplayListData *data)
{
    bool weighByX = data->mMdf->field_0x1c;
    bool keepStrips = data->mMdf->field_0xc;
    f32 minX = data->mMinX;
    f32 maxX = data->mMaxX;
    if (mDL) {
        _pGfx->Destroy(mDL);
        mDL = 0;
    }
    ERC *rc = _pGfx->Open((RCMode)1);
    rc->mName = data->mName;
    bool modulate = false;
    if (mShader->GetShader())
        modulate = mShader->GetShader()->mDef.mPasses[0].field_0x1a != 0 &&
                   mShader->GetShader()->mDef.mPasses[0].field_0x1a != 2 &&
                   mShader->GetShader()->mDef.mPasses[0].field_0x1a != 3;
    rc->EnableColorModulation(modulate);
    for (int i = 0; i < mStrips.GetCount(); i++) {
        if (mStrips[i].field_0x48) {
            for (u32 j = 0; j < mStrips[i].mNumBones; j++)
                rc->ModelMatrixIndex(j, mStrips[i].mBones[j]);
        }
        if (weighByX) {
            u8 *weights = (u8 *)AllocStripData(mStrips[i].mVertexCount * 4);
            for (u32 j = 0; j < mStrips[i].mVertexCount; j++) {
                f32 share = ((f32)mStrips[i].mPositions[j * 4] - minX) * (1.0f / (maxX - minX));
                if (share <= 0.0f)
                    share = 0.0f;
                else if (share >= 1.0f)
                    share = 1.0f;
                u8 weight = (u8)(share * 255.0f);
                u8 rest = 255 - weight;
                weights[j * 4 + 0] = weight;
                weights[j * 4 + 1] = weight;
                weights[j * 4 + 2] = rest;
                weights[j * 4 + 3] = rest;
            }
            if (mStrips[i].field_0x10)
                _modelman.Free(mStrips[i].field_0x10);
            mStrips[i].field_0x10 = weights;
        }
        DrawStrip(rc, &mStrips[i], mFlags, weighByX);
        if (mStrips[i].field_0x3c) {
            MainHeap()->Free(mStrips[i].field_0x3c);
            mStrips[i].field_0x3c = 0;
        }
    }
    rc->EnableColorModulation(false);
    mDL = _pGfx->Close(rc);
    if (!keepStrips) {
        for (int i = 0; i < mStrips.GetCount(); i++)
            DeallocateStripData(&mStrips[i], true);
    }
    EShader *shader = mShader->GetShader();
    if (shader)
        data->mBlends |= shader->mDef.mPasses[0].BlendsWithScreen();
}
#endif

// Records the strips as a display list. With weighByX each vertex gets bone weights from where it lies
// between minX and maxX, for a model that bends along x.
void ESubModelShader::BuildDisplayList(bool keepStrips, const char *name, bool weighByX, f32 minX, f32 maxX)
{
    if (mDL) {
        _pGfx->Destroy(mDL);
        mDL = 0;
    }
    ERC *rc = _pGfx->Open((RCMode)1);
    rc->mName = name;
    bool modulate = false;
    if (mShader->GetShader())
        modulate = mShader->GetShader()->mDef.mPasses[0].field_0x1a != 0 &&
                   mShader->GetShader()->mDef.mPasses[0].field_0x1a != 2 &&
                   mShader->GetShader()->mDef.mPasses[0].field_0x1a != 3;
    rc->EnableColorModulation(modulate);
    for (int i = 0; i < mStrips.GetCount(); i++) {
        if (mStrips[i].field_0x48) {
            for (u32 j = 0; j < mStrips[i].mNumBones; j++)
                rc->ModelMatrixIndex(j, mStrips[i].mBones[j]);
        }
        if (weighByX) {
            u8 *weights = (u8 *)AllocStripData(mStrips[i].mVertexCount * 4);
            for (u32 j = 0; j < mStrips[i].mVertexCount; j++) {
                f32 share = ((f32)mStrips[i].mPositions[j * 4] - minX) * (1.0f / (maxX - minX));
                if (share <= 0.0f)
                    share = 0.0f;
                else if (share >= 1.0f)
                    share = 1.0f;
                u8 weight = (u8)(share * 255.0f);
                u8 rest = 255 - weight;
                weights[j * 4 + 0] = weight;
                weights[j * 4 + 1] = weight;
                weights[j * 4 + 2] = rest;
                weights[j * 4 + 3] = rest;
            }
            if (mStrips[i].field_0x10)
                _modelman.Free(mStrips[i].field_0x10);
            mStrips[i].field_0x10 = weights;
        }
        DrawStrip(rc, &mStrips[i], mFlags, weighByX);
    }
    rc->EnableColorModulation(false);
    mDL = _pGfx->Close(rc);
    if (!keepStrips) {
        for (int i = 0; i < mStrips.GetCount(); i++)
            DeallocateStripData(&mStrips[i], true);
    }
}

// Adds each registered target's offsets, as much as its weight says.
int ESubModelShader::ApplyMorphTargetsToStripsMorph(f32 *browseWeights, f32 *userWeights)
{
    EVec3 offset(0.0f, 0.0f, 0.0f);
    EVec3 position(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < mStripsMorph.GetCount(); i++) {
        for (int j = 0; j < (int)mStripsMorph[i].mVertexCount; j++) {
            int k;
            f32 *out;
            if (mFlags & 0x10) {
                s16 *to = &mStripsMorph[i].mPositions[j * 4];
                out = &position.x;
                for (k = 0; k < 3; k++)
                    out[k] = to[k] * (1.0f / 4096.0f);
                for (k = 0; k < mNumBrowseTargets; k++) {
                    if (browseWeights[k] != 0.0f && mBrowseTargets[k]) {
                        s16 *from = &mBrowseTargets[k]->mStrips[i].mPositions[j * 4];
                        offset = GetPosition16(from);
                        position += offset * browseWeights[k];
                    }
                }
                for (k = 0; k < mNumUserTargets; k++) {
                    if (userWeights[k] != 0.0f && mUserTargets[k]) {
                        s16 *from = &mUserTargets[k]->mStrips[i].mPositions[j * 4];
                        offset = GetPosition16(from);
                        position += offset * userWeights[k];
                    }
                }
                for (k = 0; k < 3; k++)
                    to[k] = (s16)(out[k] * 4096.0f);
            } else {
                f32 *to = &((f32 *)mStripsMorph[i].mPositions)[j * 4];
                out = &position.x;
                for (k = 0; k < 3; k++)
                    out[k] = to[k];
                for (k = 0; k < mNumBrowseTargets; k++) {
                    if (browseWeights[k] != 0.0f && mBrowseTargets[k]) {
                        f32 *from = &((f32 *)mBrowseTargets[k]->mStrips[i].mPositions)[j * 4];
                        offset = GetPosition32(from);
                        position += offset * browseWeights[k];
                    }
                }
                for (k = 0; k < mNumUserTargets; k++) {
                    if (userWeights[k] != 0.0f && mUserTargets[k]) {
                        f32 *from = &((f32 *)mUserTargets[k]->mStrips[i].mPositions)[j * 4];
                        offset = GetPosition32(from);
                        position += offset * userWeights[k];
                    }
                }
                for (k = 0; k < 3; k++)
                    to[k] = out[k];
            }
        }
    }
    return 1;
}

// One texture coordinate, in its two forms. Our names.
static inline void TransformUV(s16 *uv, int first, f32 scaleX, f32 scaleY, f32 moveX, f32 moveY, bool move)
{
    f32 u;
    f32 v;
    if (move) {
        u = scaleX * (uv[first] * (1.0f / 4096.0f)) + moveX;
        v = scaleY * (uv[first + 1] * (1.0f / 4096.0f)) + moveY;
        uv[first] = (s16)(u * 4096.0f);
        uv[first + 1] = (s16)(v * 4096.0f);
    } else {
        u = uv[first] * (1.0f / 4096.0f) * scaleX;
        v = uv[first + 1] * (1.0f / 4096.0f) * scaleY;
        uv[first] = (s16)(u * 4096.0f);
        uv[first + 1] = (s16)(v * 4096.0f);
    }
}
static inline void TransformUV(f32 *uv, int first, f32 scaleX, f32 scaleY, f32 moveX, f32 moveY, bool move)
{
    f32 u;
    f32 v;
    if (move) {
        u = scaleX * uv[first] + moveX;
        v = scaleY * uv[first + 1] + moveY;
    } else {
        u = uv[first] * scaleX;
        v = uv[first + 1] * scaleY;
    }
    uv[first] = u;
    uv[first + 1] = v;
}

// Scales and moves the texture coordinates: by `a` and `b`, or by `d` and `e` when `c` is this
// submodel's shader. Without `g` the first set is only scaled. Records the list again after.
void ESubModelShader::TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e,
                                       bool f, bool g)
{
    f32 scaleX = a.x;
    f32 scaleY = a.y;
    f32 moveX = b.x;
    f32 moveY = b.y;
    if (mShaderId == c) {
        scaleX = d.x;
        scaleY = d.y;
        moveX = e.x;
        moveY = e.y;
    }
    if (scaleX == 1.0f && scaleY == 1.0f && moveX == 0.0f && moveY == 0.0f)
        return;
    bool twoUvs = (mFlags & 0x40) != 0;
    bool shorts = (mFlags & 0x10) != 0;
    int step = twoUvs ? 4 : 2;
    if (shorts) {
        for (int i = 0; i < mStrips.GetCount(); i++) {
            s16 *uvs = (s16 *)mStrips[i].field_0x4;
            if (uvs) {
                for (u32 j = 0; j < mStrips[i].mVertexCount; j++) {
                    s16 *uv = &uvs[j * step];
                    TransformUV(uv, 0, scaleX, scaleY, moveX, moveY, g);
                    if (twoUvs)
                        TransformUV(uv, 2, scaleX, scaleY, moveX, moveY, true);
                }
            }
        }
    } else {
        for (int i = 0; i < mStrips.GetCount(); i++) {
            f32 *uvs = (f32 *)mStrips[i].field_0x4;
            if (uvs) {
                for (u32 j = 0; j < mStrips[i].mVertexCount; j++) {
                    f32 *uv = &uvs[j * step];
                    TransformUV(uv, 0, scaleX, scaleY, moveX, moveY, g);
                    if (twoUvs)
                        TransformUV(uv, 2, scaleX, scaleY, moveX, moveY, true);
                }
            }
        }
    }
    if (field_0x20 && *(u8 **)((u8 *)field_0x20 + 0x10) && !*(int *)(*(u8 **)((u8 *)field_0x20 + 0x10) + 0x38))
        BuildDisplayList(f, "", false, 0.0f, 0.0f);
}

// Tries the triangle that was hit last. Only plain strips with 16-bit positions.
bool ESubModelShader::RaycastIntersectionStripLast(ESMSStrip *strip, const EVec3 &from, const EVec3 &ray,
                                                   EVec3 &hit, f32 &distance, RaycastLastHit *last)
{
    if (last && last->mValid && last->mVertex) {
        int vertex = last->mVertex;
        bool shorts = (mFlags & 0x10) != 0;
        bool indexed = (mFlags & 0x20) != 0;
        if (shorts && !indexed) {
            s16 *position = strip->mPositions;
            int first = (vertex - 2) * 4;
            EVec3 corners[3];
            corners[0].x = position[first] * (1.0f / 4096.0f);
            corners[0].y = position[first + 1] * (1.0f / 4096.0f);
            corners[0].z = position[first + 2] * (1.0f / 4096.0f);
            corners[1].x = position[first + 4] * (1.0f / 4096.0f);
            corners[1].y = position[first + 5] * (1.0f / 4096.0f);
            corners[1].z = position[first + 6] * (1.0f / 4096.0f);
            corners[2].x = position[first + 8] * (1.0f / 4096.0f);
            corners[2].y = position[first + 9] * (1.0f / 4096.0f);
            corners[2].z = position[first + 10] * (1.0f / 4096.0f);
            if (_RayTriIntersection(from, ray, corners[0], corners[1], corners[2], distance, hit, true))
                return true;
        }
    }
    return false;
}

// Tries every triangle of a strip; with `any` the first hit ends it.
// 20 of 160 words differ, all from two registers: the game loads mVertexCount before mPositions, and
// gives the position pointer s0 and the constant 3 s1. Tried: `i % 3` written out (104), one walking
// pointer (113, 147 line up), a second walking pointer (52), no `vertex`, `corners` declared first.
#ifdef NON_MATCHING
bool ESubModelShader::RaycastIntersectionStrip(ESMSStrip *strip, const EVec3 &from, const EVec3 &ray,
                                               EVec3 &hit, f32 &distance, bool any, RaycastLastHit *last)
{
    bool found = false;
    bool shorts = (mFlags & 0x10) != 0;
    bool indexed = (mFlags & 0x20) != 0;
    if (shorts && !indexed) {
        u32 count = strip->mVertexCount;
        s16 *position = strip->mPositions;
        EVec3 corners[3];
        corners[0].x = position[0] * (1.0f / 4096.0f);
        corners[0].y = position[1] * (1.0f / 4096.0f);
        corners[0].z = position[2] * (1.0f / 4096.0f);
        corners[1].x = position[4] * (1.0f / 4096.0f);
        corners[1].y = position[5] * (1.0f / 4096.0f);
        corners[1].z = position[6] * (1.0f / 4096.0f);
        for (u32 i = 2; i < count; i++) {
            s16 *vertex = &position[i * 4];
            u32 corner = i % 3;
            corners[corner].x = vertex[0] * (1.0f / 4096.0f);
            corners[corner].y = vertex[1] * (1.0f / 4096.0f);
            corners[corner].z = vertex[2] * (1.0f / 4096.0f);
            int flags = vertex[3];
            if (!(flags & 0x8000)) {
                if (_RayTriIntersection(from, ray, corners[(i - 2) % 3], corners[(i - 1) % 3], corners[i % 3],
                                        distance, hit, true)) {
                    found = true;
                    if (last) {
                        last->mSurface = flags;
                        last->mVertex = i;
                    }
                    if (any)
                        return true;
                }
            }
        }
    }
    return found;
}
#endif

bool ESubModelShader::RaycastIntersection(const EVec3 &from, const EVec3 &ray, EVec3 &hit, f32 &distance,
                                          bool any, bool notLast, RaycastLastHit *last)
{
    bool found = false;
    if (last && last->mStrip != -1 && !notLast) {
        if (RaycastIntersectionStripLast(&mStrips[last->mStrip], from, ray, hit, distance, last))
            return true;
        if (RaycastIntersectionStrip(&mStrips[last->mStrip], from, ray, hit, distance, any, last))
            return true;
    }
    for (int i = 0; i < mStrips.GetCount(); i++) {
        if (last && last->mStrip == i && !notLast)
            continue;
        if (RaycastIntersectionStrip(&mStrips[i], from, ray, hit, distance, any, last)) {
            found = true;
            if (last)
                last->mStrip = i;
            if (any)
                return true;
        }
    }
    return found;
}

// Not a match yet: 36 of 201 words, the instructions in place but for two and the registers not. The
// level's lists as one base, as two offsets and as a struct, the corner's address in the caller, in
// the helper and shared by both triangles, all keep the swapped $v0 and $v1 at the start.
#ifdef NON_MATCHING
// The instances rays are tested against, and which of them. The level is too large to declare up to
// these offsets yet. Names ours.
static inline EInstance *GetHitInstance(ERLevel *level)
{
    u8 *lists = (u8 *)level + 0x28000;
    return ((EInstance **)(lists + 0x367c))[*(int *)(lists + 0x2d14)];
}

// The model in the instance data. Name ours.
static inline ERModel *GetInstanceModel(EInstance *instance)
{
    return *(ERModel **)((u8 *)instance->GetInstanceData() + 0x2c);
}

// The three vertices that end with the one hit.
static inline void ReadCorners(EVec3 *corners, const s16 (*position)[4])
{
    corners[0].x = position[0][0] * (1.0f / 4096.0f);
    corners[0].y = position[0][1] * (1.0f / 4096.0f);
    corners[0].z = position[0][2] * (1.0f / 4096.0f);
    corners[1].x = position[1][0] * (1.0f / 4096.0f);
    corners[1].y = position[1][1] * (1.0f / 4096.0f);
    corners[1].z = position[1][2] * (1.0f / 4096.0f);
    corners[2].x = position[2][0] * (1.0f / 4096.0f);
    corners[2].y = position[2][1] * (1.0f / 4096.0f);
    corners[2].z = position[2][2] * (1.0f / 4096.0f);
}

void RaycastLastHit::ExtractVertexData(RaycastLastHit a, RaycastLastHit b, EVec3 *aCorners,
                                       EVec3 *bCorners, ERLevel *level)
{
    if (a.mInstance == -1 || b.mInstance == -1)
        return;
    EInstance *instance = GetHitInstance(level);
    if (!GetInstanceModel(instance))
        return;
    ESubModelShader &aShader = GetInstanceModel(instance)->mSubModels[a.mSubModel].mShaders[a.mShader];
    ESubModelShader &bShader = GetInstanceModel(instance)->mSubModels[b.mSubModel].mShaders[b.mShader];
    {
        const s16 (*positions)[4] = (const s16 (*)[4])aShader.mStrips[a.mStrip].mPositions;
        int first = a.mVertex - 2;
        ReadCorners(aCorners, &positions[first]);
    }
    {
        const s16 (*positions)[4] = (const s16 (*)[4])bShader.mStrips[b.mStrip].mPositions;
        int first = b.mVertex - 2;
        ReadCorners(bCorners, &positions[first]);
    }
}
#endif

int RaycastLastHit::CoincidenceTest(RaycastLastHit a, RaycastLastHit b, EVec3 *shared, ERLevel *level)
{
    int count = 0;
    if (a.mValid && b.mValid) {
        EVec3 aCorners[3];
        EVec3 bCorners[3];
        ExtractVertexData(a, b, aCorners, bCorners, level);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (aCorners[i] == bCorners[j]) {
                    shared[count].x = aCorners[i].x;
                    shared[count].y = aCorners[i].y;
                    shared[count].z = aCorners[i].z;
                    count++;
                }
            }
        }
    }
    return count;
}

bool ESubModelShader::CanColorBeModified()
{
    return false;
}
