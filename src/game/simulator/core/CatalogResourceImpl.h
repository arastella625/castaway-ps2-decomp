#ifndef GAME_SIMULATOR_CORE_CATALOGRESOURCEIMPL_H
#define GAME_SIMULATOR_CORE_CATALOGRESOURCEIMPL_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4BBF28.
#pragma interface

#include "common/types.h"
#include "common/EGlobal.h"

class ObjSelector;

extern const ELocEntry gEmptyLocEntry; // 0x4924A4, an entry of no characters; name ours

// Wii: CatalogResource, an object's catalogue strings. Its vtable (0x4BCDC8) has the
// destructor and then only __pure_virtual; the slot names are the Wii's __vt__19CatalogResourceImpl,
// which lines up with the PS2 one (0x4BBF28, checked by tools/verify_vtables.py).
class CatalogResource {
public:
    // Inline: CatalogResourceImpl's destructor only stores this vtable.
    virtual ~CatalogResource() {}
    virtual int Load(ObjSelector *selector, s16 id, bool a) = 0;
    virtual ELocString GetName() = 0;
    virtual ELocString GetDescription() = 0;
    virtual ELocString GetShortName() = 0;

    static CatalogResource *CreateInstance(); // 0x247288
};

// Wii: CatalogResourceImpl, the strings of one catalogue entry, copied from the object's
// file (ResFileData::mCatalog). The constructor (0x247288) points all three at the same
// empty string.
class CatalogResourceImpl : public CatalogResource {
public:
    ELocString mName;        // 0x04
    ELocString mDescription; // 0x08
    ELocString mShortName;   // 0x0c

    // Inlined where the game makes one; 0x247288 is new's copy. Until Load they are all the
    // same empty string.
    CatalogResourceImpl()
    {
        mName.entry = &gEmptyLocEntry;
        mDescription.entry = &gEmptyLocEntry;
        mShortName.entry = &gEmptyLocEntry;
    }
    ~CatalogResourceImpl();
    // 0 when the file has the entry, else -1. The bool is unused on PS2.
    int Load(ObjSelector *selector, s16 id, bool a);
    ELocString GetName();
    ELocString GetDescription();
    ELocString GetShortName();
};

#endif
