#ifndef GAME_EROOMWALL_H
#define GAME_EROOMWALL_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "common/EVec3Length.h"
#include "base/core/EContainerStream.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/EIWallPart.h"
#include "game/ERoom.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

// Wii: EIFenceWall, the piece a fence is drawn as. Only what ERoom's code uses is declared.
class EIFenceWall : public EIWallPart {
public:
    EIFenceWall(int &segment, CTilePt &tile, int style); // 0x31A520

    virtual int VisibilityTest(E3DWindow &window);       // 0x347CD0

    static int m_fenceCount;          // 0x49AA70  fence pieces built. Name ours
    static f32 GetFenceMeterValue(); // 0x347CB0

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }
};

// Wii: ERoomWall, a straight run of wall along one segment of its tiles.
class ERoomWall {
public:
    CTilePt mStart;                 // 0x00
    CTilePt mEnd;                   // 0x03
    EVec3 mPos;                     // 0x08  UpdateWallFade passes it on. Name ours
    TNodeList<EIWallPart *> mParts; // 0x14  one per tile
    int mSegment;                   // 0x20
    int mSide;                      // 0x24  a TileWalls::DiagonalSideSelector
    u16 mRoom;                      // 0x28  the room on this side
    bool mOpaque[2];                // 0x2c  by view
    f32 mShortDist[2];              // 0x34

    static u32 m_tileCount; // 0x49AA2C  Wii's names
    static u32 m_wallCount; // 0x49AA30

    // Wii: a function; inlined in EFenceWall's.
    ERoomWall() : mParts(true)
    {
        mOpaque[0] = false;
        mOpaque[1] = false;
        mShortDist[0] = 0.0f;
        mShortDist[1] = 0.0f;
    }
    ERoomWall(int segment, int side, CTilePt &tile, bool addPart); // 0x31BC08

    void *operator new(unsigned int size)
    {
        void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
        memset(block, 0, size);
        return block;
    }
#ifdef EROOMWALL_OUT_OF_LINE
    void operator delete(void *block); // 0x348358
#else
    void operator delete(void *block) { MainHeap()->Free(block); }
#endif

    virtual ~ERoomWall();                       // 0x348388
    virtual void SafeDelete();                  // 0x343298
    virtual bool IsWallsOpaque(int context);    // 0x347D18
    virtual bool CalWallsOpaque(int context);   // 0x347D28
    virtual f32 CalShortDistToCam(int context); // 0x31A3C8

    // Wii's names.
    int CountWalls();                                        // 0x3486E8
    void DrawWall(ERC *erc);                                 // 0x31C350
    int DrawWallpaperPreview(ERC *erc, const EVec2 &pos);    // 0x31C930
    int HasSegment(int segment, CTilePt &a, CTilePt &b) const; // 0x31F0C8
    int DeleteWallAtTile(CTilePt &tile);                     // 0x31F2A8
    void RemoveWallsFromWorld();                             // 0x31F440
    static float GetWallMeterValue(int &count);              // 0x31A158
    static void GetWallDims(int segment, int side, EVec3 &start, EVec3 &end); // 0x31BE28
    // Inlined on PS2. The Wii's has the same name with a small g; PS2 doesn't look at the cursor.
    static EVec3 &Normalized(EVec3 v)
    {
        Normalize(v);
        return v;
    }
    static void GetWallNormalOnSideOfCursor(const EVec3 &start, const EVec3 &end, const EVec2 &cursor,
                                            EVec2 &normal)
    {
        EVec3 dir = Normalized(end - start);
        normal.x = -dir.y;
        normal.y = dir.x;
    }

    // Inlined on PS2.
    void SetWallUpDownMode(int mode, bool force)
    {
        NLIteratorPtrType *node = mParts.Head();
        while (node) {
            TNodeList<EIWallPart *>::GetValue(node)->SetWallState(mode, force);
            node = node->mNext;
        }
    }
    void AddTile(const CTilePt &tile, TileWalls &walls, int segment, int side)
    {
        mEnd = tile;
        mParts.AddTail(new EIWallPart(walls, segment, side, tile));
    }
    EIWallPart *GetWallAtTile(CTilePt &tile)
    {
        NLIteratorPtrType *node = mParts.Head();
        while (node) {
            EIWallPart *part = TNodeList<EIWallPart *>::GetValue(node);
            CTilePt where;
            part->GetPoint(where, false);
            if (tile.GetX() == where.GetX() && tile.GetY() == where.GetY())
                return part;
            node = node->mNext;
        }
        return 0;
    }
};

// Wii: EFenceWall, a fence or a gate on one tile.
class EFenceWall : public ERoomWall {
public:
    EFenceWall(int &segment, CTilePt &tile, int style)
    {
        mParts.AddTail(new EIFenceWall(segment, tile, style));
    }

    virtual ~EFenceWall();                    // 0x3432D0
    virtual void SafeDelete();                // 0x343318
    virtual bool IsWallsOpaque(int context);  // 0x343350
    virtual bool CalWallsOpaque(int context); // 0x343358
};

// Wii: ERoomWallPtr, the run ProcessCell is adding to. It does not own it.
class ERoomWallPtr {
public:
    ERoomWall *mPtr;

    ERoomWallPtr() { mPtr = 0; }
    ~ERoomWallPtr() { mPtr = 0; }
    ERoomWall *GetPtr() const { return mPtr; }
    void SetPtr(ERoomWall *wall) { mPtr = wall; }
    void Delete()
    {
        if (mPtr)
            mPtr->SafeDelete();
        mPtr = 0;
    }
};

#endif
