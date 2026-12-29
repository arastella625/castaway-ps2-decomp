// CTilePt's members are called here, not inlined.
#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/tsc6/HUTIO.h"
#include "base/core/EContainerStream.h"
#include "common/EASTLVector.h"
#include "engine/manager/EBinaryManager.h"
#include "engine/resource/ERBinary.h"

using namespace eastl;

VECTOR_INSERT_N(CTilePt, InlineAllocate, ElementCopy)

HRObjectRecord::~HRObjectRecord()
{
}

HRObjectFloorRecord::~HRObjectFloorRecord()
{
}

// The file is a list of records. A record's first word has its kind in the top byte and the
// number of words that follow in the low one.
// Not matching: 512 words against 508, 494 of them the game's in order. All of the difference is
// in the lists' constructors: the game stores each list's flag straight to the stack, and this
// keeps the last three lists' addresses in registers, which moves the file's pointer from a0 to a3.
// Tried: ENodeList and TNodeList, with and without the bool; the flag set in the body, by an
// initialiser, through a setter and as a bool; one or two pointers to the data; the lists first.
#ifdef NON_MATCHING
int HUTIO::ReadHutRecipe(HutRecipe *recipe, u32 id)
{
    ERBinary *binary = (ERBinary *)_binaryman.AddRef(id, 0, 0);
    if (!binary)
        return 0;
    int *start = (int *)binary->mData;
    int *end = start + binary->mSize / 4;
    TNodeList<CTilePt *> floors(true);
    TNodeList<CTilePt *> walls(true);
    TNodeList<HRObjectRecord *> objects(true);
    TNodeList<HRObjectFloorRecord *> objectFloors(true);
    int *data = start;
    do {
        int header = *data;
        int kind = header >> 24;
        int length = header & 0xFF;
        CTilePt tile;
        switch (kind) {
        case 100:
        case 103:
        case 104:
        case 111:
        case 114:
        case 115:
        case 119: {
            int y = data[1];
            int x = data[2];
            int rotation = data[3];
            int guid = data[4];
            tile = CTilePt(x, y, 1);
            objects.AddTail(new HRObjectRecord(tile, rotation, guid));
            break;
        }
        case 102: {
            int y = data[1];
            int x = data[2];
            tile = CTilePt(x, y, 1);
            objectFloors.AddTail(new HRObjectFloorRecord(tile));
            break;
        }
        }
        data += length + 1;
    } while (data < end);
    _binaryman.DelRef(id, (EResourceManager::DelRefMode)1);

    eastl::vector<CTilePt, eastl::allocator> tiles;
    tiles.reserve(floors.GetSize() + walls.GetSize() + objectFloors.GetSize());
    if (floors.GetSize() > 0) {
        for (NLIteratorPtrType *node = floors.Head(); node; node = node->mNext)
            tiles.push_back(*(CTilePt *)node->mValue);
    }
    if (walls.GetSize() > 0) {
        for (NLIteratorPtrType *node = walls.Head(); node; node = node->mNext)
            tiles.push_back(*(CTilePt *)node->mValue);
    }
    if (objectFloors.GetSize() > 0) {
        for (NLIteratorPtrType *node = objectFloors.Head(); node; node = node->mNext)
            tiles.push_back(*(CTilePt *)node->mValue);
    }

    recipe->mTiles.reserve(tiles.size());
    int minX = 0x80;
    int maxX = 0;
    int minY = 0x80;
    int maxY = 0;
    CTilePt *position;
    for (position = tiles.begin(); position != tiles.end(); ++position) {
        CTilePt tile(*position);
        if (tile.GetXOutOfLine() < minX)
            minX = tile.GetXOutOfLine();
        if (tile.GetXOutOfLine() > maxX)
            maxX = tile.GetXOutOfLine();
        if (tile.GetYOutOfLine() < minY)
            minY = tile.GetYOutOfLine();
        if (tile.GetYOutOfLine() > maxY)
            maxY = tile.GetYOutOfLine();
    }
    recipe->mWidth = maxX - minX + 1;
    recipe->mHeight = maxY - minY + 1;

    // Each tile once.
    u32 count = 0;
    for (position = tiles.begin(); position != tiles.end(); ++position) {
        CTilePt tile(*position);
        tile.SetX(tile.GetXOutOfLine() - minX);
        tile.SetY(tile.GetYOutOfLine() - minY);
        if (eastl::find(recipe->mTiles.begin(), recipe->mTiles.end(), tile) == recipe->mTiles.end()) {
            recipe->mTiles.push_back(tile);
            count++;
        }
    }
    recipe->mTiles.resize(count);
    tiles.clear();

    // The records' tiles count from the hut's corner too.
    if (floors.GetSize() > 0) {
        for (NLIteratorPtrType *node = floors.Head(); node; node = node->mNext) {
            CTilePt *tile = (CTilePt *)node->mValue;
            tile->SetX(tile->GetXOutOfLine() - minX);
            tile->SetY(tile->GetYOutOfLine() - minY);
            recipe->mFloors.AddTail((u32)tile);
        }
    }
    if (walls.GetSize() > 0) {
        for (NLIteratorPtrType *node = walls.Head(); node; node = node->mNext) {
            CTilePt *tile = (CTilePt *)node->mValue;
            tile->SetX(tile->GetXOutOfLine() - minX);
            tile->SetY(tile->GetYOutOfLine() - minY);
            recipe->mWalls.AddTail((u32)tile);
        }
    }
    if (objects.GetSize() > 0) {
        for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
            CTilePt *tile = (CTilePt *)node->mValue;
            tile->SetX(tile->GetXOutOfLine() - minX);
            tile->SetY(tile->GetYOutOfLine() - minY);
            recipe->mObjects.AddTail((u32)tile);
        }
    }
    recipe->mInitialized = true;
    return 1;
}
#endif
