#ifndef COMMON_ERQUICKDATA_H
#define COMMON_ERQUICKDATA_H

#pragma interface

#include "common/types.h"
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"

// One table of a quickdata resource. Only what the decompiled code reads is known.
struct ERQTable {
    const char *field_0x0;  // 0x00  the name
    void *rows;             // 0x04  the first row
    const char **field_0x8; // 0x08  the rows' names, sorted; 0 for a table without any
    u32 count;              // 0x0c
    u32 field_0x10;         // 0x10  a row's size in bytes; 0 stands for 1
};

// The block ReloadXImage reads: a header, then the tables sorted by name.
struct ERQImage {
    u32 field_0x0;
    u32 field_0x4;
    int mTableCount; // 0x08
    u8 pad_0xc[0xc];
    ERQTable mTables[1]; // 0x18
};

// Wii: ERQuickdata, a resource of named tables with named rows. The Wii build looks tables
// and rows up through templates with an out-parameter (GetTable<T>, GetRow<T>). The PS2
// build calls two plain functions that return the result, at 0x455030 and 0x455140; their
// names here are ours.
// PS2 vtable 0x504FF0.
class ERQuickdata : public EResource {
public:
    ERQImage *mImage; // 0x14  the tables, one block that ReloadXImage reads and relocates
    u32 mImageSize;   // 0x18

    void *operator new(unsigned int size);
    void operator delete(void *block);

    ERQuickdata();             // 0x454E60
    virtual ~ERQuickdata();    // 0x454EB8
    void reset();              // 0x454F38
    void UnlockImage();        // 0x454F88  empty
    void Load(EFile *file, int language); // 0x454F90

    const ERQTable *GetTable(const char *typeName);
    const void *GetRow(const ERQTable *table, const char *rowName);
    // Wii: findRow, the table holding a row and the row's index in it (0x455258).
    const ERQTable *findRow(const void *row, u32 *index);
    // Wii: the table whose rows hold this address, between the two indices; -1 for none.
    int FindTable(int low, int high, const char *name); // inline, our name
    int findTableIndex(int low, int high, const void *row); // 0x445050
};

// Wii: EQuickdataManager and its global _quickdataman.
// PS2 vtable 0x501778.
class EQuickdataManager : public EResourceManager {
public:
    // Wii: GetCurrentLanguage, inlined on PS2 (GameData::GetLocalizedSims2Logo).
    int mLanguage; // 0xd38

    virtual ~EQuickdataManager();                                               // 0x411EC0
    virtual EAHeap *GetHeap();                                                  // 0x411F90
    virtual bool CanCache(EResource *resource);                                 // 0x411F80
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags); // 0x411FB0

    ERQuickdata *AddRef(u32 id, EFile *file, int a);
    int GetCurrentLanguage() const { return mLanguage; }
    // Wii: a function; inlined on PS2 (ESimsApp::Init).
    void SetCurrentLanguage(int language)
    {
        FreeUnreferencedResources();
        mLanguage = language;
    }
};
extern EQuickdataManager _quickdataman; // 0x58D9B8

inline void *ERQuickdata::operator new(unsigned int size)
{
    return _quickdataman.Alloc(size, 8);
}

inline void ERQuickdata::operator delete(void *block)
{
    _quickdataman.Free(block);
}

#endif
