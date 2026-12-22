#ifndef GAME_SIMULATOR_CORE_C2DARRAY_H
#define GAME_SIMULATOR_CORE_C2DARRAY_H

#include "common/types.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/utility/BString.h"

class ReconBuffer;

// Wii: _c2DArray, a named two-dimensional array of elements of one size, the base of cArray<T>.
// One allocation holds a pointer for each x, then every element by x and y. All arrays are in
// one list, so that no two have the same name.
class _c2DArray {
public:
    _c2DArray *mNext;    // 0x00
    int mYSize;          // 0x04  Wii: GetYSize
    int mXSize;          // 0x08  Wii: GetXSize
    char **mRows;        // 0x0c  by x; mRows[0] is the start of the elements
    BString mName;       // 0x10
    int mElementSize;    // 0x14

    typedef void *(*AllocFn)(u32 size);
    typedef void (*FreeFn)(void *block);

    _c2DArray(int elementSize, int xSize, int ySize, const BString &name); // 0x252140
    ~_c2DArray();                                  // 0x2521E0
    static void AddArray(_c2DArray *array);        // 0x252260
    static void RemoveArray(const _c2DArray *array); // 0x252278
    void SetName(const BString &name);             // 0x206D68
    bool SetSize(int xSize, int ySize);            // 0x206928
    void ClearBytes(s8 value);                     // 0x2522B8
    void CopyFrom(const _c2DArray *other);         // 0x252308
    int ReadFromDisk(iResFile *file, int type, s16 id, ResCallback swizzle); // 0x251FF8
    int WriteToDisk(iResFile *file, int type, s16 id, bool a);               // 0x2066E0
    void DoStream(ReconBuffer *buffer, bool a);    // 0x206A50
    // Empty: the elements' bytes are swapped by the callback ReadFromDisk was given.
    static void Swizzle(void *data, int size);     // 0x252138

    static AllocFn GetAllocFn() { return sAllocFn; }
    static FreeFn GetFreeFn() { return sFreeFn; }
    static _c2DArray *GetArray(const BString &name);

    static _c2DArray *sArrayList; // 0x492648
    static AllocFn sAllocFn;   // 0x49264C, name ours
    static FreeFn sFreeFn;     // 0x492650, name ours
};

// Wii: CWallArray and CFloorArray, the grids cFixedWorld copies to undo a wall or floor edit:
// a TileWallStorage or a floor byte per tile. PS2 inlines both constructors.
class CWallArray : public _c2DArray {
public:
    CWallArray(int xSize, int ySize) : _c2DArray(8, xSize, ySize, BString("")) {}
};
class CFloorArray : public _c2DArray {
public:
    CFloorArray(int xSize, int ySize) : _c2DArray(1, xSize, ySize, BString("")) {}
};

#endif
