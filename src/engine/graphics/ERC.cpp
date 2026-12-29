#include "engine/graphics/ERC.h"
#include "common/eastl.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/EDL.h"
#include "engine/graphics/EDLEntry.h"
#include "engine/graphics/EGEVert.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ELights.h"

#pragma implementation "engine/graphics/ERC.h"

// Wii: both out of line there.
inline void ERC::AddTextureReference(ETexture *texture)
{
    mDL->mTextures.AddTail((u32)texture);
}

inline void ERC::AddDisplayListReference(EDL *dl)
{
    mDL->mDisplayLists.AddTail((u32)dl);
    mDL->mTextures.AddTail(0);
}

// The data the new list's entries will point at stays: the caller may have allocated it.
void ERC::Send()
{
    if (mHasCommands && !mTerminated) {
        Terminate();
        EAllocGroup allocs(0x1000);
        allocs.MoveContents(mDL->mAllocs);
        _pGfx->Execute(mDL, true);
        mDL = 0;
        Init((RCMode)0);
        mDL->mAllocs.MoveContents(allocs);
        EDLEntry *entries = AllocFlushable(0x1000, 16);
        mDL->mEntries = entries;
        mNextEntry = entries;
    }
}

// A list that needs more model matrices than are loaded is left out.
void ERC::DisplayList(EDL *dl)
{
    if (dl && dl->mNumMatrices <= mNumMatrices) {
        BeginCommand(0, 0);
        mDL->mVertexCount += dl->mVertexCount;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_DisplayList;
        entry->mData = dl;
        if (!dl->mTextures.mList.IsEmpty() || !dl->mDisplayLists.mList.IsEmpty())
            AddDisplayListReference(dl);
        EndCommand();
    }
}

// A mode 1 list that fits one block is copied into a block of its exact size.
void ERC::Terminate()
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Terminate;
    mTerminated = true;
    mDL->mTerminated = true;
    mDL->mNumMatrices = mMaxMatrixIndex + 1;
    if (mMode == 1 && mNumBlocks == 1 && mEntriesLeft != 0) {
        int size = (u8 *)mNextEntry - (u8 *)mDL->mEntries;
        void *block = mDL->mAllocs.mHeap->MallocWrapper(size, 0);
        if (block) {
            memcpy(block, mDL->mEntries, size);
            mDL->mEntryAllocs.RemoveAllocExternal(mDL->mEntries);
            mDL->mAllocs.mHeap->Free(mDL->mEntries);
            mDL->mEntries = (EDLEntry *)block;
            AllocFlushableExternal(block, size);
        }
    }
    EndCommand();
}

void ERC::LightsRadiosity(const EVec3 &a, const EVec3 &b, f32 c)
{
}

void ERC::ProcessFrameEffects(int a, void *data)
{
}

void *ERC::AllocVertexData(u32 size)
{
    return 0;
}

void ERC::SetVertexMorphingOnOrOff(bool on)
{
}

void ERC::EndCommand()
{
    mHasCommands = true;
    mOpenCommands--;
}

ERC::ERC()
{
    mNumBlocks = 0;
    mOpenCommands = 0;
    ResetMatrixIds();
    mMatrixIdsChanged = false;
    mMatrices = 0;
    mNumMatrices = 0;
    mMatricesChanged = false;
    field_0x54 = 0;
    field_0x58 = 0;
}

ERC::~ERC()
{
}

void ERC::Init(RCMode mode)
{
    mMode = mode;
    SetVertexMorphingOnOrOff(true);
    mDL = _pGfx->AllocDL(mode);
    EDLEntry *entries = AllocFlushable(0x1000, 16);
    mNumBlocks++;
    mDL->mEntries = entries;
    mEntriesLeft = 0x200;
    mNextEntry = entries;
    mHasCommands = false;
    mTerminated = false;
    mOpenCommands = 0;
    mPrimitive = 0;
    mMaxMatrixIndex = -1;
}

// Matrices are only queued; the first other command after them writes them out.
void ERC::BeginCommand(int primitive, int type)
{
    int last = mPrimitive;
    mPrimitive = primitive;
    if (last == 1 && primitive != 1)
        FlushQueuedMatrices();
    if (primitive == 2 && last != 2)
        GeometrySetup();
    if (primitive != 1 || last != primitive)
        mOpenCommands++;
}

// One entry always stays free, for Connect.
EDLEntry *ERC::NewEntry(int words)
{
    EDLEntry *entry;
    if (words < mEntriesLeft) {
        entry = mNextEntry;
        mEntriesLeft -= words;
        mNextEntry = entry + words;
    } else {
        EDLEntry *block = AllocFlushable(0x1000, 16);
        if (!block) {
            mNextEntry = 0;
            return 0;
        }
        entry = block;
        mNumBlocks++;
        Connect(mNextEntry, block);
        mNextEntry = entry + words;
        mEntriesLeft = 0x200 - words;
    }
    return entry;
}

void ERC::Connect(EDLEntry *from, EDLEntry *to)
{
    from->mCommand = EDL_Connect;
    from->mData = to;
}

void ERC::TriStrip(const EGEVert *verts, int count)
{
    if (count) {
        void *data = AllocAndCopy(verts, count * 0x50);
        BeginCommand(2, 1);
        mDL->mVertexCount += count;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_TriStrip;
        entry->mCount = count;
        entry->mData = data;
        EndCommand();
    }
}

void ERC::TriStrip(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                   const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs)
{
    if (count) {
        positions = (const f32 *)AllocAndCopy(positions, count * 16);
        int sets = twoUvs ? 4 : 2;
        int size = count * 4;
        uvs = (const f32 *)AllocAndCopy(uvs, sets * size);
        colors = (const u8 *)AllocAndCopy(colors, count * 4);
        normals = (const s8 *)AllocAndCopy(normals, count * 4);
        matrixIds = (const u8 *)AllocAndCopy(matrixIds, count * 4);
        BeginCommand(2, 1);
        mDL->mVertexCount += count;
        EDLArrays *entry = (EDLArrays *)NewEntry(4);
        entry->mCommand = EDL_TriStripArrays;
        entry->mValue = count;
        entry->mPositions = positions;
        entry->mUvs = uvs;
        entry->mColors = colors;
        entry->mNormals = normals;
        entry->mMatrixIds = matrixIds;
        EndCommand();
    }
}

// The name says it would keep the caller's arrays, but both only call the copying ones.
void ERC::TriStripRef(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                      const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs)
{
    TriStrip(count, positions, uvs, colors, normals, matrixIds, unused, twoUvs);
}

void ERC::TriStrip(int count, const s16 *positions, const s16 *uvs, const u8 *colors,
                   const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs)
{
    if (count) {
        positions = (const s16 *)AllocAndCopy(positions, count * 8);
        int sets = twoUvs ? 4 : 2;
        int size = count * 2;
        uvs = (const s16 *)AllocAndCopy(uvs, sets * size);
        colors = (const u8 *)AllocAndCopy(colors, count * 4);
        normals = (const s8 *)AllocAndCopy(normals, count * 4);
        matrixIds = (const u8 *)AllocAndCopy(matrixIds, count * 4);
        BeginCommand(2, 1);
        mDL->mVertexCount += count;
        EDLArrays *entry = (EDLArrays *)NewEntry(4);
        entry->mCommand = EDL_TriStripShortArrays;
        entry->mValue = count;
        entry->mPositions = positions;
        entry->mUvs = uvs;
        entry->mColors = colors;
        entry->mNormals = normals;
        entry->mMatrixIds = matrixIds;
        entry->mId = 0;
        EndCommand();
    }
}

void ERC::TriStripRef(int count, const s16 *positions, const s16 *uvs, const u8 *colors,
                      const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs)
{
    TriStrip(count, positions, uvs, colors, normals, matrixIds, unused, twoUvs);
}

// A box in the material and texture already set, half see-through: a strip around it, then one
// for the right side and one for the left.
void ERC::DrawBox(const EVec3 &min, const EVec3 &max)
{
    Texture(0, 0);
    SetAlpha(0.25f);
    ZTest(true, 2, 1, 0);

    EGEVert *verts = (EGEVert *)Alloc(10 * sizeof(EGEVert), 16);
    verts[0].mColor[0] = 128;
    verts[0].mColor[1] = 128;
    verts[0].mColor[2] = 128;
    verts[0].mColor[3] = 128;
    verts[0].mNormal[0] = 0;
    verts[0].mNormal[1] = 0;
    verts[0].mNormal[2] = 127;
    verts[0].mNormal[3] = 0;
    verts[0].SetUV(EVec2(1.0f));
    verts[0].mPosition.Set(max.x, max.y, max.z, 1.0f);
    verts[1] = verts[0];
    verts[1].mPosition.Set(min.x, max.y, max.z, 1.0f);
    verts[2] = verts[0];
    verts[2].mPosition.Set(max.x, min.y, max.z, 1.0f);
    verts[3] = verts[0];
    verts[3].mPosition.Set(min.x, min.y, max.z, 1.0f);
    verts[4] = verts[0];
    verts[4].mPosition.Set(max.x, min.y, min.z, 1.0f);
    verts[5] = verts[0];
    verts[5].mPosition.Set(min.x, min.y, min.z, 1.0f);
    verts[6] = verts[0];
    verts[6].mPosition.Set(max.x, max.y, min.z, 1.0f);
    verts[7] = verts[0];
    verts[7].mPosition.Set(min.x, max.y, min.z, 1.0f);
    verts[8] = verts[0];
    verts[9] = verts[1];
    TriStrip(verts, 10);

    verts[0].mPosition.Set(max.x, max.y, max.z, 1.0f);
    verts[1] = verts[0];
    verts[1].mPosition.Set(max.x, min.y, max.z, 1.0f);
    verts[2] = verts[0];
    verts[2].mPosition.Set(max.x, max.y, min.z, 1.0f);
    verts[3] = verts[0];
    verts[3].mPosition.Set(max.x, min.y, min.z, 1.0f);
    TriStrip(verts, 4);

    verts[0].mPosition.Set(min.x, min.y, max.z, 1.0f);
    verts[1] = verts[0];
    verts[1].mPosition.Set(min.x, max.y, max.z, 1.0f);
    verts[2] = verts[0];
    verts[2].mPosition.Set(min.x, min.y, min.z, 1.0f);
    verts[3] = verts[0];
    verts[3].mPosition.Set(min.x, max.y, min.z, 1.0f);
    TriStrip(verts, 4);

    ZTest(true, 2, 0, 0);
    SetAlpha(1.0f);
}

void ERC::TriFan(const EGEVert *verts, int count)
{
}

void ERC::TriList(const EGEVert *verts, int count)
{
}

void ERC::QuadList(const EGEVert *verts, int count)
{
}

void ERC::QuadList(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                   const s8 *normals, const s8 *const *unused, bool twoUvs)
{
}

void ERC::LineList(const EGEVert *verts, int count)
{
    if (count) {
        verts = (const EGEVert *)AllocAndCopy(verts, count * 0x50);
        BeginCommand(2, 5);
        mDL->mVertexCount += count;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_LineList;
        entry->mCount = count;
        entry->mData = (void *)verts;
        EndCommand();
    }
}

void ERC::LineStrip(const EGEVert *verts, int count)
{
    if (count) {
        verts = (const EGEVert *)AllocAndCopy(verts, count * 0x50);
        BeginCommand(2, 4);
        mDL->mVertexCount += count;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_LineStrip;
        entry->mCount = count;
        entry->mData = (void *)verts;
        EndCommand();
    }
}

void ERC::PointList(const EGEVert *verts, int count)
{
}

void ERC::PointList(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                    const s8 *normals, const u8 *matrixIds)
{
    if (count) {
        positions = (const f32 *)AllocAndCopy(positions, count * 16);
        uvs = (const f32 *)AllocAndCopy(uvs, count * 8);
        colors = (const u8 *)AllocAndCopy(colors, count * 4);
        normals = (const s8 *)AllocAndCopy(normals, count * 4);
        matrixIds = (const u8 *)AllocAndCopy(matrixIds, count * 4);
        BeginCommand(2, 7);
        mDL->mVertexCount += count;
        EDLArrays *entry = (EDLArrays *)NewEntry(4);
        entry->mCommand = EDL_PointListArrays;
        entry->mValue = count;
        entry->mPositions = positions;
        entry->mUvs = uvs;
        entry->mColors = colors;
        entry->mNormals = normals;
        entry->mMatrixIds = matrixIds;
        EndCommand();
    }
}

void ERC::SpriteList(const EGEVert *verts, int count)
{
    if (count) {
        verts = (const EGEVert *)AllocAndCopy(verts, count * 0x50);
        BeginCommand(2, 6);
        mDL->mVertexCount += count;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_SpriteList;
        entry->mCount = count;
        entry->mData = (void *)verts;
        EndCommand();
    }
}

void ERC::SpriteList(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                     const s8 *normals, const u8 *matrixIds)
{
    if (count) {
        positions = (const f32 *)AllocAndCopy(positions, count * 16);
        uvs = (const f32 *)AllocAndCopy(uvs, count * 8);
        colors = (const u8 *)AllocAndCopy(colors, count * 4);
        normals = (const s8 *)AllocAndCopy(normals, count * 4);
        matrixIds = (const u8 *)AllocAndCopy(matrixIds, count * 4);
        BeginCommand(2, 6);
        mDL->mVertexCount += count;
        EDLArrays *entry = (EDLArrays *)NewEntry(4);
        entry->mCommand = EDL_SpriteListArrays;
        entry->mValue = count;
        entry->mPositions = positions;
        entry->mUvs = uvs;
        entry->mColors = colors;
        entry->mNormals = normals;
        entry->mMatrixIds = matrixIds;
        EndCommand();
    }
}

void ERC::ParticleListInfo(EGEParticleListInfo *info)
{
}

int ERC::ParticleListBegin(u32 a, u32 b)
{
    return 0;
}

void ERC::ParticleListEnd(u32 a)
{
}

void ERC::ParticleList(int count, const EGEPackedParticle *particles)
{
    if (count) {
        particles = (const EGEPackedParticle *)AllocAndCopy(particles, count * 64);
        BeginCommand(0, 12);
        mDL->mVertexCount += count * 2;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_ParticleList;
        entry->mCount = count;
        entry->mData = (void *)particles;
        EndCommand();
    }
}

// BUG: the copied streaks are never put in the entry, so nothing can draw them.
void ERC::LineStreakList(int count, const EVec4 &a, const EVec4 &b, EGELineStreak *streaks)
{
    if (count) {
        AllocAndCopy(streaks, count * 32);
        BeginCommand(0, 13);
        mDL->mVertexCount += count * 2;
        EDLLineStreaks *entry = (EDLLineStreaks *)NewEntry(5);
        entry->mCommand = EDL_LineStreakList;
        entry->mValue = count;
        entry->mColors[0] = a;
        entry->mColors[1] = b;
        EndCommand();
    }
}

void ERC::ParticleListRot(int count, const EGEPackedParticle *particles)
{
    if (count) {
        particles = (const EGEPackedParticle *)AllocAndCopy(particles, count * 64);
        BeginCommand(0, 12);
        mDL->mVertexCount += count * 2;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_ParticleListRot;
        entry->mCount = count;
        entry->mData = (void *)particles;
        EndCommand();
    }
}

void ERC::Viewport(EViewport *viewport)
{
    void *data = AllocAndCopy(viewport, 0x20);
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Viewport;
    entry->mData = data;
    EndCommand();
}

void ERC::ClipRect(const TRect<f32> &rect)
{
    BeginCommand(0, 0);
    EDLClipRect *entry = (EDLClipRect *)NewEntry(3);
    entry->mCommand = EDL_ClipRect;
    entry->mRect.left = rect.left;
    entry->mRect.top = rect.top;
    entry->mRect.right = rect.right;
    entry->mRect.bottom = rect.bottom;
    EndCommand();
}

void ERC::Scissor(TRect<f32> *rect)
{
    void *data = AllocAndCopy(rect, sizeof(*rect));
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Scissor;
    entry->mData = data;
    EndCommand();
}

void ERC::ModelMatrixList(const EMat4 *matrices, int count)
{
    BeginCommand(1, 0);
    void *copy = Alloc(count * sizeof(EMat4), 16);
    mNumMatrices = count;
    mMatrices = copy;
    memcpy(copy, matrices, count * sizeof(EMat4));
    ResetMatrixIds();
    mMatricesChanged = true;
    mMatrixIdsChanged = true;
}

void ERC::ModelMatrixIndex(int slot, int index)
{
    if ((u32)index < 0xF8 && mMaxMatrixIndex < index)
        mMaxMatrixIndex = index;
    BeginCommand(1, 0);
    mMatrixIds[slot] = index;
    mMatrixIdsChanged = true;
}

void ERC::ModelMatrices(const EMat4 *matrices, int count)
{
    ModelMatrixList(matrices, count);
    int max = 4;
    int used = count < max ? count : max;
    for (int i = 0; i < used; i++)
        mMatrixIds[i] = i;
    if (mMaxMatrixIndex < count - 1)
        mMaxMatrixIndex = count - 1;
    mMatrixIdsChanged = true;
}

// 0xFE is past the indices ModelMatrixIndex counts: the identity.
void ERC::ModelMatrixId()
{
    ModelMatrixIndex(0, 0xFE);
}

void ERC::FlushQueuedMatrices()
{
    if (mMatricesChanged) {
        mMatricesChanged = false;
        if (mMatrices) {
            EDLEntry *entry = NewEntry(1);
            entry->mCommand = EDL_ModelMatrixList;
            entry->mArg1 = mNumMatrices;
            entry->mArgs.mArg3 = 0;
            entry->mArgs.mArg2 = 0;
            entry->mData = mMatrices;
        }
    }
    if (mMatrixIdsChanged) {
        mMatrixIdsChanged = false;
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_ModelMatrixIds;
        entry->mArgs.mArg3 = 0;
        entry->mArgs.mArg2 = 0;
        entry->mArg1 = 0;
        for (int i = 0; i < 4; i++)
            entry->mBytes[i] = mMatrixIds[i];
    }
    EndCommand();
}

void ERC::ViewMatrix(const EMat4 *matrix, int index, f32 unused)
{
    void *data = AllocAndCopy(matrix, sizeof(EMat4));
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_ViewMatrix;
    entry->mData = data;
    EndCommand();
}

void ERC::ProjectionMatrix(const EMat4 *matrix)
{
    void *data = AllocAndCopy(matrix, sizeof(EMat4));
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_ProjectionMatrix;
    entry->mData = data;
    EndCommand();
}

void ERC::WindowMatrix(const EMat4 *matrix)
{
    void *data = AllocAndCopy(matrix, sizeof(EMat4));
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_WindowMatrix;
    entry->mData = data;
    EndCommand();
}

void ERC::Texture(ETexture *texture, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Texture;
    entry->mArg1 = stage;
    entry->mData = texture;
    if (texture)
        AddTextureReference(texture);
    EndCommand();
}

void ERC::EnableGeometryModes(u32 modes)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_EnableGeometryModes;
    entry->mValue = modes;
    EndCommand();
}

void ERC::DisableGeometryModes(u32 modes)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_DisableGeometryModes;
    entry->mValue = ~modes;
    EndCommand();
}

void ERC::SetGeometryModes(u32 modes)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SetGeometryModes;
    entry->mValue = modes;
    EndCommand();
}

void ERC::EnableRasterModes(u32 modes, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_EnableRasterModes;
    entry->mArg1 = stage;
    entry->mValue = modes;
    EndCommand();
}

void ERC::DisableRasterModes(u32 modes, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_DisableRasterModes;
    entry->mArg1 = stage;
    entry->mValue = ~modes;
    EndCommand();
}

void ERC::SetRasterModes(u32 modes, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SetRasterModes;
    entry->mArg1 = stage;
    entry->mValue = modes;
    EndCommand();
}

void ERC::SaveState()
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SaveState;
    EndCommand();
}

void ERC::RestoreState()
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_RestoreState;
    EndCommand();
}

void ERC::Lights(ELights *lights)
{
    ELights *copy = (ELights *)AllocAndCopy(lights, sizeof(ELights));
    int a = copy ? copy->mNumDirectional : 0;
    int b = copy ? copy->mNumPoints : 0;
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Lights;
    entry->mArg1 = a;
    entry->mArgs.mArg2 = b;
    entry->mArgs.mArg3 = 0;
    entry->mData = copy;
    EndCommand();
}

void ERC::Material(EMaterial *material)
{
    void *data = AllocAndCopy(material, 0x20);
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Material;
    entry->mData = data;
    EndCommand();
}

void ERC::VertexMorphWeightsList(f32 *weights)
{
}

void ERC::MipMapSetup(const EGEVert *verts, int count, bool a, bool b)
{
}

void ERC::SetMipMap(f32 bias, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SetMipMap;
    entry->mArg1 = stage;
    entry->mFloat = bias;
    EndCommand();
}

void ERC::Callback(void (*function)(u32, u16, u8), u32 a, u16 b, u8 c)
{
    BeginCommand(0, 0);
    EDLEntry *arguments = NewEntry(1);
    arguments->mCommand = EDL_CallbackArguments;
    arguments->mValue = a;
    arguments->mCount = b;
    arguments->mArg1 = c;
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Callback;
    entry->mData = (void *)function;
    EndCommand();
}

void ERC::RectList(int count, f32 *rects, const EVec4 &color, f32 c)
{
    if (count) {
        rects = (f32 *)AllocAndCopy(rects, count * 32);
        BeginCommand(0, 0);
        EDLRectList *entry = (EDLRectList *)NewEntry(4);
        entry->mCommand = EDL_RectList;
        entry->mArg1 = 0;
        entry->mCount = count;
        entry->mData = rects;
        entry->mColor.x = color.x;
        entry->mColor.y = color.y;
        entry->mColor.z = color.z;
        entry->mColor.w = color.w;
        entry->mDepth = c;
        EndCommand();
    }
}

void ERC::RectListRot(int count, f32 *rects, const EVec4 &color, f32 c)
{
    if (count) {
        rects = (f32 *)AllocAndCopy(rects, count * 64);
        BeginCommand(0, 0);
        EDLRectList *entry = (EDLRectList *)NewEntry(4);
        entry->mCommand = EDL_RectListRot;
        entry->mCount = count;
        entry->mData = rects;
        entry->mColor.x = color.x;
        entry->mColor.y = color.y;
        entry->mColor.z = color.z;
        entry->mColor.w = color.w;
        entry->mDepth = c;
        EndCommand();
    }
}

void ERC::Rect(const EVec2 &pos, const EVec2 &size, const EVec2 &a, const EVec2 &b,
               const EVec4 &color, f32 c)
{
    BeginCommand(0, 0);
    EDLRect *entry = (EDLRect *)NewEntry(8);
    entry->mCommand = EDL_Rect;
    entry->mPos.x = pos.x;
    entry->mPos.y = pos.y;
    entry->mSize.x = size.x;
    entry->mSize.y = size.y;
    entry->mUv0.x = a.x;
    entry->mUv0.y = a.y;
    entry->mUv1.x = b.x;
    entry->mUv1.y = b.y;
    entry->mColor.x = color.x;
    entry->mColor.y = color.y;
    entry->mColor.z = color.z;
    entry->mColor.w = color.w;
    entry->mDepth = c;
    EndCommand();
}

void ERC::Rect(const EVec2 &pos, const EVec2 &size, const EVec4 *color, const EVec2 &a,
               const EVec2 &b, f32 c)
{
    BeginCommand(0, 0);
    EDLRect *entry = (EDLRect *)NewEntry(8);
    entry->mCommand = EDL_Rect;
    entry->mPos.x = pos.x;
    entry->mPos.y = pos.y;
    entry->mSize.x = size.x;
    entry->mSize.y = size.y;
    entry->mUv0.x = a.x;
    entry->mUv0.y = a.y;
    entry->mUv1.x = b.x;
    entry->mUv1.y = b.y;
    entry->mColor.x = color->x;
    entry->mColor.y = color->y;
    entry->mColor.z = color->z;
    entry->mColor.w = color->w;
    entry->mDepth = c;
    EndCommand();
}

void ERC::DirectRect(const EVec2 &pos, const EVec2 &size, const EVec4 &color, f32 c)
{
    BeginCommand(0, 0);
    EDLDirectRect *entry = (EDLDirectRect *)NewEntry(6);
    entry->mCommand = EDL_DirectRect;
    entry->mPos.x = pos.x;
    entry->mPos.y = pos.y;
    entry->mSize.x = size.x;
    entry->mSize.y = size.y;
    entry->mColor.x = color.x;
    entry->mColor.y = color.y;
    entry->mColor.z = color.z;
    entry->mColor.w = color.w;
    entry->mDepth = c;
    EndCommand();
}

void ERC::EnvironmentMap(bool enable, bool normals, int stage)
{
    if (enable)
        TextureMatrix(&_pGfx->mEnvironmentMatrix, (ETCTransformSource)(normals ? 4 : 1), true, false,
                      stage);
    else
        DisableGeometryModes(stage ? 0x100 : 0x80);
}

void ERC::TextureMatrix(const EMat4 *matrix, ETCTransformSource source, bool a, bool b, int stage)
{
    if (matrix) {
        BeginCommand(0, 0);
        matrix = (const EMat4 *)AllocAndCopy(matrix, sizeof(EMat4));
        EDLEntry *entry = NewEntry(1);
        entry->mCommand = EDL_TextureMatrix;
        entry->mData = (void *)matrix;
        entry->mArg1 = source;
        u32 modes = stage == 1 ? 0x100 : 0x80;
        if (a)
            modes |= 0x200;
        if (b)
            modes |= 0x400;
        entry->mArgs.mArg2 = modes >> 7;
        EndCommand();
    } else {
        DisableGeometryModes(stage ? 0x100 : 0x80);
    }
}

void ERC::RecalcMatrices(int a, int b)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_RecalcMatrices;
    entry->mArg1 = a;
    entry->mArgs.mArg2 = b;
    EndCommand();
}

void ERC::Debug(u32 a, u32 b)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Debug;
    entry->mValue = a;
    entry->mArg1 = b;
    EndCommand();
}

void ERC::GeometrySetup()
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_GeometrySetup;
    EndCommand();
}

void ERC::ZTest(bool enable, int write, int a, int function)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_ZTest;
    entry->mArg1 = enable;
    entry->mArgs.mArg2 = write;
    entry->mArgs.mArg3 = a;
    entry->mValue = function;
    EndCommand();
}

void ERC::AlphaTest(bool enable, int function, f32 reference, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_AlphaTest;
    entry->mArg1 = enable;
    entry->mArgs.mArg2 = function;
    entry->mArgs.mArg3 = (int)(reference * 127.0f);
    entry->mValue = stage;
    EndCommand();
}

void ERC::Stencil(int a, int b, int c)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Stencil;
    entry->mArg1 = a;
    entry->mArgs.mArg2 = b;
    entry->mArgs.mArg3 = c;
    EndCommand();
}

void ERC::SetColorModulation(int a, EVec4 color)
{
}

void ERC::EnableColorModulation(bool enable)
{
}

void ERC::SetBlendMode(int a, int b, int c, int d, f32 fixedAlpha, int stage)
{
    u8 fixed = (int)(fixedAlpha * 127.0f);
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SetBlendMode;
    entry->mCount = stage;
    entry->mValue = a | b << 2 | c << 4 | d << 6 | fixed << 8;
    EndCommand();
}

void ERC::SetBlendModePass3(int a, int b, int c, int d, int e)
{
}

void ERC::SetTextureAlphaValue(u8 a, u8 b, u8 c)
{
}

void ERC::SetCombineMode(int mode, int stage)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SetCombineMode;
    entry->mCount = stage;
    entry->mValue = mode;
    EndCommand();
}

void ERC::RenderSurface(ERenderSurface *surface, int index)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_RenderSurface;
    entry->mArg1 = index;
    entry->mData = surface;
    EndCommand();
}

void ERC::SaveImageData(ERenderSurface *surface)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SaveImageData;
    entry->mData = surface;
    EndCommand();
}

// The only one that keeps the caller's arrays.
void ERC::Vertex(int count, int id, const f32 *positions, const f32 *uvs, const u8 *colors,
                 const s8 *normals, const u8 *matrixIds)
{
    if (count) {
        BeginCommand(2, 0);
        mDL->mVertexCount += count;
        EDLArrays *entry = (EDLArrays *)NewEntry(4);
        entry->mCommand = EDL_Vertex;
        entry->mValue = count;
        entry->mPositions = positions;
        entry->mUvs = uvs;
        entry->mColors = colors;
        entry->mNormals = normals;
        entry->mMatrixIds = matrixIds;
        entry->mId = id;
        EndCommand();
    }
}

void ERC::TriIndexed(int count, const u8 *indices)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_TriIndexed;
    entry->mCount = count;
    entry->mData = (void *)indices;
    EndCommand();
}

void ERC::Noop()
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_Noop;
    EndCommand();
}

void ERC::SetDebugMarker(int marker)
{
}

void ERC::MovieFrame(EMovie *movie)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_MovieFrame;
    entry->mData = movie;
    EndCommand();
}

void ERC::SetAlpha(f32 alpha)
{
    BeginCommand(0, 0);
    EDLEntry *entry = NewEntry(1);
    entry->mCommand = EDL_SetAlpha;
    entry->mFloat = alpha;
    EndCommand();
}

void ERC::SetAlphaPlane(f32 a, EVec4 plane, f32 b, f32 c)
{
}

void ERC::SetFogValues(f32 a, const EVec4 &color)
{
}

void ERC::CopyScreenToTexture(ETexture *texture, const EVec4 &rect, const EVec2 &pos)
{
    BeginCommand(0, 0);
    EDLCopyScreen *entry = (EDLCopyScreen *)NewEntry(4);
    entry->mCommand = EDL_CopyScreenToTexture;
    entry->mData = texture;
    entry->mZ = (int)rect.z;
    entry->mY = (int)rect.y;
    entry->mW = (int)rect.w;
    entry->mX = (int)rect.x;
    entry->mToX = (int)pos.x;
    entry->mToY = (int)pos.y;
    EndCommand();
}

void *ERC::Alloc(u32 size, int alignment)
{
    return mDL->mAllocs.Alloc(size, alignment);
}

EDLEntry *ERC::AllocFlushable(u32 size, int alignment)
{
    return (EDLEntry *)mDL->mEntryAllocs.Alloc(size, alignment);
}

void ERC::AllocFlushableExternal(void *block, int size)
{
    mDL->mEntryAllocs.AllocExternal(block);
}

void *ERC::AllocAndCopy(const void *data, int size)
{
    if (!data)
        return 0;
    void *copy = mDL->mAllocs.Alloc(size, 16);
    memcpy(copy, data, size);
    return copy;
}

// Draws a rectangle that writes only depth.
void ERC::ZClear(f32 left, f32 top, f32 right, f32 bottom, f32 z)
{
    AlphaTest(true, 1, 0.5f, 0);
    ZTest(true, 1, 0, 0);
    SetRasterModes(0x40, 0);
    SetBlendMode(0, 1, 2, 1, 0.0f, 0);
    SetCombineMode(0, 0);
    Texture(0, 0);
    DisableGeometryModes(0x20);
    Rect(EVec2(left, top), EVec2(right, bottom), EVec2(0.0f), EVec2(1.0f), EVec4(1.0f), z);
    AlphaTest(true, 5, 0.5f, 0);
    ZTest(true, 2, 0, 0);
}

// Draws a rectangle that writes only the stencil value.
void ERC::StencilClear(f32 left, f32 top, f32 right, f32 bottom, int value)
{
    ZTest(true, 1, 1, 0);
    AlphaTest(false, 5, 0.5f, 0);
    SetRasterModes(0x40, 0);
    Stencil(2, 0, value);
    Rect(EVec2(left, top), EVec2(right, bottom), EVec2(0.0f), EVec2(0.0f),
         EVec4(1.0f, 0.0f, 0.0f, 0.0f), 1.0f);
    Stencil(0, 0, 0);
    AlphaTest(true, 5, 0.5f, 0);
    ZTest(true, 2, 0, 0);
}
