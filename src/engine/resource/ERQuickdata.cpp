#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "common/ERQuickdata.h"
#include "common/StringFunctions.h"

// Wii name: reads a relocatable image into `image` (a new block when 0), one language of it.
void *ReloadXImage(EFile *file, void *image, u32 &size, int language); // 0x445500

ERQuickdata::ERQuickdata() : mImage(0), mImageSize(0)
{
}

ERQuickdata::~ERQuickdata()
{
    reset();
}

void ERQuickdata::reset()
{
    if (mImage)
        UnlockImage();
    _quickdataman.Free(mImage);
    mImage = 0;
    mImageSize = 0;
}

void ERQuickdata::UnlockImage()
{
}

void ERQuickdata::Load(EFile *file, int language)
{
    if (mImage)
        UnlockImage();
    _quickdataman.Free(mImage);
    mImage = 0;
    mImageSize = 0;
    mImage = (ERQImage *)ReloadXImage(file, 0, mImageSize, language);
    if (mImage)
        field_0x10_a = mImageSize;
}

// A binary search by name; -1 for none. The game has it as a loop that tests the name again at
// each step and keeps nothing in registers across steps: this compiler's tail recursion.
inline int ERQuickdata::FindTable(int low, int high, const char *name)
{
    if (name) {
        int difference = high - low;
        if (difference < 0)
            return -1;
        if (difference == 0)
            return strcmp(name, mImage->mTables[low].field_0x0) == 0 ? low : -1;
        int middle = low + difference / 2;
        difference = strcmp(name, mImage->mTables[middle].field_0x0);
        if (difference == 0)
            return middle;
        if (difference > 0)
            return FindTable(middle + 1, high, name);
        return FindTable(low, middle - 1, name);
    }
    return -1;
}

static inline int FindName(const char **names, int low, int high, const char *name)
{
    if (!name || !names)
        return -1;
    int range = high - low;
    if (range < 0)
        return -1;
    if (range == 0)
        return strcmp(name, names[low]) == 0 ? low : -1;
    int middle = low + range / 2;
    int order = strcmp(name, names[middle]);
    if (order == 0)
        return middle;
    if (order > 0)
        return FindName(names, middle + 1, high, name);
    return FindName(names, low, middle - 1, name);
}

const ERQTable *ERQuickdata::GetTable(const char *typeName)
{
    const ERQTable *table = 0;
    if (typeName) {
        int index = FindTable(0, mImage->mTableCount - 1, typeName);
        if (index >= 0)
            table = &mImage->mTables[index];
    }
    return table;
}

const void *ERQuickdata::GetRow(const ERQTable *table, const char *rowName)
{
    const void *row = 0;
    if (table && rowName && table->field_0x8) {
        int size = table->field_0x10 ? table->field_0x10 : 1;
        int index = FindName(table->field_0x8, 0, table->count - 1, rowName);
        if (index >= 0)
            row = (u8 *)table->rows + index * size;
    }
    return row;
}

#ifdef NON_MATCHING
// 68 of 76 words match, and the game has 87: its one `return -1` sits in the middle of the
// function, and it tests a table's row size with branches where we get a conditional move. Tried
// fourteen shapes: nested and flat tests, the size and the end of a table as inline functions, and
// the table's fields through a pointer or read directly.
int ERQuickdata::findTableIndex(int low, int high, const void *row)
{
    int difference = high - low;
    if (difference < 0)
        return -1;
    if (difference == 0) {
        ERQImage *image = mImage;
        u32 start = (u32)image->mTables[low].rows;
        if (!start || (u32)row < start)
            return -1;
        u32 size = image->mTables[low].field_0x10 ? image->mTables[low].field_0x10 : 1;
        if ((u32)row < size * image->mTables[low].count + start)
            return low;
        return -1;
    }
    int middle = low + difference / 2;
    ERQImage *image = mImage;
    u32 start = (u32)image->mTables[middle].rows;
    if (!start) {
        // A table without rows: use the end of the last one before it that has some.
        for (int i = middle - 1; i >= 0; i--) {
            start = (u32)image->mTables[i].rows;
            if (start) {
                u32 size = image->mTables[i].field_0x10 ? image->mTables[i].field_0x10 : 1;
                start = size * image->mTables[i].count + start;
                break;
            }
        }
    }
    if ((u32)row < start)
        return findTableIndex(low, middle - 1, row);
    u32 size = image->mTables[middle].field_0x10 ? image->mTables[middle].field_0x10 : 1;
    if ((u32)row < size * image->mTables[middle].count + start)
        return middle;
    return findTableIndex(middle + 1, high, row);
}
#endif

const ERQTable *ERQuickdata::findRow(const void *row, u32 *index)
{
    int tableIndex = findTableIndex(0, mImage->mTableCount - 1, row);
    const ERQTable *table = 0;
    if (tableIndex >= 0) {
        ERQImage *image = mImage;
        u32 size = image->mTables[tableIndex].field_0x10 ? image->mTables[tableIndex].field_0x10 : 1;
        u32 offset = (u8 *)row - (u8 *)image->mTables[tableIndex].rows;
        u32 rowIndex = offset / size;
        if (offset % size == 0) {
            *index = rowIndex;
            table = &image->mTables[tableIndex];
        }
    }
    return table;
}
