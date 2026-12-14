#ifndef GAME_SIMULATOR_CORE2_PROPTABLEIMPL_H
#define GAME_SIMULATOR_CORE2_PROPTABLEIMPL_H

#pragma interface

#include "common/types.h"
#include "common/Vector.h"

class PropRef;

// Wii: PropRefTable, one property table in a loaded quick-data file, 8 bytes.
struct PropRefTable {
    VECTOR<PropRef *> mEntries; // 0x00  Wii: VECTOR<PropRef *>
    s16 field_0x4; // 0x04
};

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// Wii: PropTable, abstract: its vtable (0x4B88F0) has only the destructor (0x1E5D80), which
// PropTableImpl's inlines. The slots are Wii's.
class PropTable {
public:
    virtual ~PropTable() {}
    virtual int Load(u32 a, s16 b) = 0;
    virtual s16 GetID() = 0;
    virtual PropRef *GetEntry(int i) = 0;
    virtual int GetEntryName(int a) = 0;
    virtual int CountEntries() const = 0;

    // Wii's names. The game's name list has CreateInstance at 0x1DEA50, which is
    // PropTableImpl's constructor, and AUTOPTR<PropTable>::CreateInstance here.
    static PropTable *CreateInstance();           // 0x1DE9F0
    static void DestroyInstance(PropTable *table); // 0x1DEA18
};

class PropTableImpl : public PropTable {
public:
    const PropRefTable *field_0x4; // 0x04  found by Load

    PropTableImpl(); // 0x1DEA50, stores the vtable at 0x4B6F60
    ~PropTableImpl();
    int Load(u32 a, s16 b);
    s16 GetID();
    PropRef *GetEntry(int i);
    int GetEntryName(int a);
    int CountEntries() const;
};

#endif
