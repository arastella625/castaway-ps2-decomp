#ifndef GAME_EROOM_H
#define GAME_EROOM_H

#include "common/types.h"
#include "base/core/EContainerStream.h"
#include "base/core/ERedBlackTree.h"

// Wii: TRedBlackTree<int, V>, a tree of objects by number. The game's other TRedBlackTree is in
// AnimProps.h, with only what the animation code uses, so this one has a name of ours.
template <class V> class TRoomTree : public ERedBlackTree {
public:
    static V GetValue(ERedBlackTreeNode *node) { return (V)node->mValue; }
    ERedBlackTreeNode *Find(int key, V *value) const { return ERedBlackTree::Find(key, (u32 *)value); }
    ERedBlackTreeNode *Insert(int key, V value, bool allowDuplicate)
    {
        return ERedBlackTree::Insert(key, (u32)value, allowDuplicate);
    }
    // Wii: SafeDeleteAll, inlined on PS2 (EIFloor::DestroyFloors).
    void SafeDeleteAll()
    {
        ERedBlackTreeNode *node = Head();
        while (node) {
            V value = GetValue(node);
            node = node->mNext;
            value->SafeDelete();
        }
        RemoveAll();
    }
    void DeleteAll()
    {
        ERedBlackTreeNode *node = Head();
        while (node) {
            ERedBlackTreeNode *next = node->mNext;
            delete GetValue(node);
            node = next;
        }
        RemoveAll();
    }
};

class CTilePt;
class ERC;
class ERoomWall;
class ERoomWallPtr;
class EVec2;
class TileWalls;

// Wii: WallFadeParms, how the walls between the camera and the Sim fade. SetupInterestFade hands
// them to TrapezoidFade::SetParms. Names ours, from Validate.
struct WallFadeParms {
    int mEnabled;     // 0x00  UpdateWallFade
    f32 mFar;         // 0x04
    f32 mNear;        // 0x08
    f32 field_0xc;    // 0x0c
    f32 field_0x10;   // 0x10
    f32 field_0x14;   // 0x14
    f32 field_0x18;   // 0x18
    f32 field_0x1c;   // 0x1c
    f32 mRange;       // 0x20  mFar - mNear
    f32 mInvRange;    // 0x24
    bool field_0x28;  // 0x28  Wii: a byte

    void Validate(); // 0x348730
};

// Wii: ERoomOcclude, what one room hides, for each of the two views. 0x20 bytes.
struct ERoomOcclude {
    f32 mShortDist[2];   // 0x00  the nearest wall's distance to the camera
    f32 mDistFade[2];    // 0x08  0 far away, 1 near. Name ours
    int mWallsOpaque[2]; // 0x10  Wii +0x10, a byte each: IsRoomWallsOpaque
    int mRoofOpaque[2];  // 0x18  IsRoomRoofOpaque
};

// Wii: ERoom, every wall of the house, in straight runs (EHouse +0x08). One list for each
// segment and side a wall can have, and a list for each room.
class ERoom {
public:
    typedef TNodeList<ERoomWall *> WallList;

    int field_0x0;            // 0x00  Wii: a byte. Both ends clear it
    // By segment bit, and for the diagonals by side. Names ours, from ProcStandardWalls' table.
    WallList mWalls8;         // 0x04
    WallList mWalls4;         // 0x10
    WallList mWalls2;         // 0x1c
    WallList mWalls1;         // 0x28
    WallList mWalls10Side2;   // 0x34
    WallList mWalls10Side4;   // 0x40
    WallList mWalls20Side3;   // 0x4c
    WallList mWalls20Side1;   // 0x58
    WallList mFences;         // 0x64
    WallList *mWallLists[9];  // 0x70  GetWallListByDirection: the nine above, in order
    TRoomTree<WallList *> mRoomWalls;   // 0x94  by room
    TRoomTree<ERoomOcclude *> mOcclude; // 0xa0  by room
    f32 mFadeFar;             // 0xac  300. Names ours, from CalShortDistToCam
    f32 mFadeNear;            // 0xb0  200

    static WallFadeParms *s_wallFadeParms; // 0x49AA34
    // Wii's names: one with an interactor in the player's hands (direct control), one without.
    static WallFadeParms s_wallFadeParmsDC;      // 0x5149B0
    static WallFadeParms s_wallFadeParmsClassic; // 0x5149E0

    ERoom();                     // 0x31D028
    // The walls' render instance, which EHouse owns.
    ~ERoom();                    // 0x31D178

    // Wii's names.
    void Init();                                                        // 0x31E138
    void InitRoomLookupTab();                                           // 0x31D588
    void ProcStandardWalls(bool byX, int &wallCount, int &tileCount, bool build); // 0x31E240
    void ProcDiagonalWalls(int &wallCount, int &tileCount, bool build); // 0x31E508
    // Goes on with the wall on the tile before, or starts one.
    void ProcessCell(WallList &list, ERoomWallPtr &wall, CTilePt &tile, int segment, int side,
                     TileWalls &walls, int direction, int &wallCount, int &tileCount,
                     bool build);                                       // 0x31E8B0
    // Whether the lot has room for the walls (or fences) in the world: 0, or 1 for too many
    // rooms, 2 for fences and 3 for walls.
    int PreviewWallBuild(bool fences);                                  // 0x31ECC8
    void CalAllRoomOpaque(int context);                                 // 0x31D740
    void CalRoofOpaque(int context);                                    // 0x31D800
    void CalShortDistToCam(int context);                                // 0x31DBE0
    void UpdateWallFade(int context);                                   // 0x31DF00
    void SetWallState(int mode);                                        // 0x348658  an EWallUpDownStateType
    int GetNumWalls(u16 room);                                          // 0x348458
    int DrawWallpaperPreview(ERC *erc, u16 room, const EVec2 &pos);     // 0x3484D0
    WallList *GetWallListByDirection(int direction);                    // 0x348588
    int IsRoomWallsOpaque(int room, int context);                       // 0x3485A8
    int IsRoomRoofOpaque(int room, int context);                        // 0x348608
    class EIWallPart *GetWallFromTileAndSegment(int segment, CTilePt &tile) const; // 0x31F580
    void DeleteERoomWallContainingSegment(int segment, CTilePt &a, CTilePt &b);    // 0x31F6A8
    // Both return what the door or window on the wall cost.
    static int DeleteWallAtTile(const CTilePt &tile, TileWalls &walls, int segment); // 0x31F8C8
    static int KillArchitecturalObject(const CTilePt &tile, int segment, int &cost,
                                       bool kill);                      // 0x31FA28
};

#endif
