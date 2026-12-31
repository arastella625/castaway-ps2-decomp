#define CTILEPT_DECLARE_ONLY
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "engine/graphics/EGEVert.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "game/EHouse.h"
#include "game/ERoomWall.h"

extern "C" f32 fabsf(f32 x);

// Wii: __ct__5EVec3FRC5EVec2.
static inline EVec3 OnGround(const EVec2 &v) { return EVec3(v.x, v.y, 0.0f); }

// The Wii adds with EVec3::operator+=; the PS2 code leaves z alone.
static inline void MoveFlat(EVec3 &pos, const EVec3 &by)
{
    pos.Set(pos.x + by.x, pos.y + by.y, pos.z);
}

// Draws the run as one tinted strip above the walls, a colour for each segment.
void ERoomWall::DrawWall(ERC *erc)
{
    EVec3 start = mStart.GetEVec3M();
    EVec3 end = mEnd.GetEVec3M();
    GetWallDims(mSegment, mSide, start, end);
    int length = (int)Mag(start - end);
    if (length < 1)
        length = 1;
    EGEVert *verts = (EGEVert *)erc->Alloc(4 * sizeof(EGEVert), 16);
    switch (mSegment) {
    case 8:
        verts[0].mColor[0] = 128;
        verts[0].mColor[1] = 0;
        verts[0].mColor[2] = 0;
        break;
    case 4:
        verts[0].mColor[0] = 0;
        verts[0].mColor[1] = 128;
        verts[0].mColor[2] = 0;
        break;
    case 1:
        verts[0].mColor[0] = 0;
        verts[0].mColor[1] = 0;
        verts[0].mColor[2] = 128;
        break;
    case 2:
        verts[0].mColor[0] = 128;
        verts[0].mColor[1] = 128;
        verts[0].mColor[2] = 0;
        break;
    case 0x20:
        if (mSide == 1) {
            verts[0].mColor[0] = 128;
            verts[0].mColor[1] = 0;
            verts[0].mColor[2] = 128;
        } else {
            verts[0].mColor[0] = 0;
            verts[0].mColor[1] = 128;
            verts[0].mColor[2] = 128;
        }
        break;
    case 0x10:
        if (mSide == 2) {
            verts[0].mColor[0] = 0;
            verts[0].mColor[1] = 0;
            verts[0].mColor[2] = 0;
        } else {
            verts[0].mColor[0] = 128;
            verts[0].mColor[1] = 128;
            verts[0].mColor[2] = 128;
        }
        break;
    default:
        return;
    }
    verts[0].mColor[3] = 0x44;
    verts[0].mNormal[0] = 0;
    verts[0].mNormal[1] = 127;
    verts[0].mNormal[2] = 0;
    verts[0].mNormal[3] = 0;
    verts[0].mPosition.Set(start.x, start.y, 6.5f, 1.0f);
    verts[1] = verts[0];
    verts[1].mPosition.Set(end.x, end.y, 6.5f, 1.0f);
    verts[2] = verts[0];
    verts[2].mPosition.Set(start.x, start.y, 3.5f, 1.0f);
    verts[3] = verts[0];
    verts[3].mPosition.Set(end.x, end.y, 3.5f, 1.0f);
    verts[0].mUVs.Set(1.0f, -length, 0.0f, 0.0f);
    verts[1].mUVs.Set(1.0f, 0.0f, 0.0f, 0.0f);
    verts[2].mUVs.Set(0.0f, -length, 0.0f, 0.0f);
    verts[3].mUVs.Set(0.0f, 0.0f, 0.0f, 0.0f);
    erc->ModelMatrixId();
    _globals.mDefaultShader->Select(erc, 0);
    erc->ZTest(true, 2, 0, 0);
    erc->TriStrip(verts, 4);
}

// Draws the run a wall's height high, one strip a tile, on the side the cursor is on. Returns how
// many tiles long it is.
int ERoomWall::DrawWallpaperPreview(ERC *erc, const EVec2 &cursor)
{
    EVec3 start = mStart.GetEVec3M();
    EVec3 end = mEnd.GetEVec3M();
    GetWallDims(mSegment, mSide, start, end);
    int tiles;
    if (start.x == end.x)
        tiles = (int)fabsf(start.y - end.y);
    else
        tiles = (int)fabsf(start.x - end.x);
    EVec2 normal;
    GetWallNormalOnSideOfCursor(start, end, cursor, normal);
    if (mSegment == 2 || mSegment == 4 || mSide == 1 || mSide == 2)
        normal = -normal;
    MoveFlat(start, OnGround(0.04f * normal));
    MoveFlat(end, OnGround(0.04f * normal));
    int length = (int)Mag(start - end);
    if (length < 1)
        length = 1;
    EGEVert *verts = (EGEVert *)erc->Alloc(4 * sizeof(EGEVert), 16);
    f32 stepX = (end.x - start.x) / length;
    f32 stepY = (end.y - start.y) / length;
    for (int i = 0; i < length; i++) {
        verts[0].mColor[0] = 128;
        verts[0].mColor[1] = 128;
        verts[0].mColor[2] = 128;
        verts[0].mColor[3] = 128;
        verts[0].mNormal[0] = 0;
        verts[0].mNormal[1] = 127;
        verts[0].mNormal[2] = 0;
        verts[0].mNormal[3] = 128;
        verts[0].mPosition.Set(start.x + stepX * i, start.y + stepY * i, 3.0f, 1.0f);
        verts[1] = verts[0];
        verts[1].mPosition.Set(verts[0].mPosition.x + stepX, verts[0].mPosition.y + stepY, 3.0f, 1.0f);
        verts[2] = verts[0];
        verts[2].mPosition.Set(verts[0].mPosition.x, verts[0].mPosition.y, 0.0f, 1.0f);
        verts[3] = verts[0];
        verts[3].mPosition.Set(verts[1].mPosition.x, verts[1].mPosition.y, 0.0f, 1.0f);
        verts[0].mUVs.Set(1.0f, -1.0f, 0.0f, 0.0f);
        verts[1].mUVs.Set(1.0f, 0.0f, 0.0f, 0.0f);
        verts[2].mUVs.Set(0.0f, -1.0f, 0.0f, 0.0f);
        verts[3].mUVs.Set(0.0f, 0.0f, 0.0f, 0.0f);
        erc->TriStrip(verts, 4);
    }
    return tiles;
}
