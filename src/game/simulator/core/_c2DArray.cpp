#include "game/simulator/core/_c2DArray.h"
#include "common/ReconBuffer.h"
#include "common/StringFunctions.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/utility/StackString.h"

extern "C" void *memmove(void *to, const void *from, unsigned int count);

extern ResCallback sCurEntrySwizzle; // 0x510980

void *_Default2dArrayAlloc(u32 size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void _Default2dArrayFree(void *block)
{
    MainHeap()->Free(block);
}

// A resource that starts with a nonzero element size is the old form: three shorts, one unused
// pointer for each x, then the elements as they are in memory.
int _c2DArray::ReadFromDisk(iResFile *file, int type, s16 id, ResCallback swizzle)
{
    sCurEntrySwizzle = swizzle;
    Memory::HandleNode *handle = file->GetByID(type, id, Swizzle);
    if (!handle)
        return file->GetError();
    s16 *data = (s16 *)handle->mData;
    int elementSize = data[0];
    if (elementSize) {
        int xSize = data[1];
        int ySize = data[2];
        mElementSize = elementSize;
        if (!SetSize(xSize, ySize))
            return -1;
        int size = elementSize * xSize * ySize;
        void *elements = (void **)data + xSize + 2;
        if (size)
            memcpy(mRows[0], elements, size);
        file->Release(handle);
        return 0;
    }
    ReconBuffer buffer(data, Memory::HGetSize(handle), ReconBuffer::kRead, false);
    DoStream(&buffer, false);
    return 0;
}

void _c2DArray::Swizzle(void *data, int size)
{
}

_c2DArray::_c2DArray(int elementSize, int xSize, int ySize, const BString &name)
{
    mElementSize = elementSize;
    mRows = 0;
    mYSize = -1;
    mXSize = -1;
    AddArray(this);
    SetName(name);
    SetSize(xSize, ySize);
    ClearBytes(0);
}

_c2DArray::~_c2DArray()
{
    if (mRows)
        GetFreeFn()(mRows);
    RemoveArray(this);
    mRows = 0;
    mElementSize = 0;
    mYSize = -1;
    mXSize = -1;
}

// SetName has both inline; the constructor and the destructor call them.
static inline void LinkArray(_c2DArray *array)
{
    array->mNext = _c2DArray::sArrayList;
    _c2DArray::sArrayList = array;
}

static inline void UnlinkArray(const _c2DArray *array)
{
    _c2DArray **link = &_c2DArray::sArrayList;
    while (*link) {
        if (*link == array) {
            *link = array->mNext;
            return;
        }
        link = &(*link)->mNext;
    }
}

void _c2DArray::AddArray(_c2DArray *array)
{
    LinkArray(array);
}

void _c2DArray::RemoveArray(const _c2DArray *array)
{
    UnlinkArray(array);
}

void _c2DArray::ClearBytes(s8 value)
{
    if (mXSize > 0 && mYSize > 0)
        memset(mRows[0], value, mXSize * mYSize * mElementSize);
}

// Does nothing unless both have the same sizes.
void _c2DArray::CopyFrom(const _c2DArray *other)
{
    if (other && other->mElementSize == mElementSize && mXSize == other->mXSize && mYSize == other->mYSize) {
        int size = mXSize * mYSize * other->mElementSize;
        if (size > 0)
            memmove(mRows[0], other->mRows[0], size);
    }
}

// The old contents are lost.
bool _c2DArray::SetSize(int xSize, int ySize)
{
    if (ySize == mYSize && xSize == mXSize && mRows)
        return true;
    if (mRows)
        GetFreeFn()(mRows);
    mYSize = ySize;
    mXSize = xSize;
    if (xSize <= 0 || ySize <= 0) {
        mRows = 0;
        return true;
    }
    mRows = (char **)GetAllocFn()(xSize * ySize * mElementSize + xSize * sizeof(char *));
    if (mRows) {
        mRows[0] = (char *)(mRows + mXSize);
        for (int x = 1; x < mXSize; x++)
            mRows[x] = mRows[x - 1] + mYSize * mElementSize;
    }
    return mRows != 0;
}

int _c2DArray::WriteToDisk(iResFile *file, int type, s16 id, bool a)
{
    int size = mXSize * mYSize * mElementSize + 0x40;
    Memory::HandleNode *handle = Memory::HAlloc(size);
    if (!handle)
        return -200;
    ReconBuffer buffer(handle->mData, size, ReconBuffer::kWrite, false);
    DoStream(&buffer, a);
    Memory::HSetSize(handle, buffer.mPos);
    StackString<64> name;
    name.copy(mName.c_str());
    file->Add(handle, type, id, name, true);
    int error = file->GetError();
    if (error) {
        Memory::HFree(handle);
    } else {
        file->Write(handle);
        error = file->GetError();
    }
    return error;
}

inline _c2DArray *_c2DArray::GetArray(const BString &name)
{
    for (_c2DArray *array = sArrayList; array; array = array->mNext) {
        if (array->mName == name)
            return array;
    }
    return 0;
}

// A name already taken gets 0, 1, 2... after it.
void _c2DArray::SetName(const BString &name)
{
    UnlinkArray(this);
    mName = name;
    int number = 0;
    while (true) {
        bool taken;
        if (mName.length() == 0)
            taken = true;
        else if (GetArray(mName))
            taken = true;
        else
            taken = false;
        if (!taken)
            break;
        char text[512];
        Sprintf(text, "%s%d", name.c_str(), number);
        number++;
        mName = text;
    }
    LinkArray(this);
}
