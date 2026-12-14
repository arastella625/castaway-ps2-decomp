#ifndef GAME_SIMULATOR_CORE2_QUICKDATASOUNDINFO_H
#define GAME_SIMULATOR_CORE2_QUICKDATASOUNDINFO_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"

class StringBuffer;

class ObjectDataID;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// Its interface ID is 0x6bf17876.
class QuickDataSoundInfo : public IConsoleUnknown {
public:
    u8 mResourceName[0x48]; // 0x04  a StringBuffer
    u32 field_0x4c;         // 0x4c  the sound entry's second word
    ObjectDataID mDataID;   // 0x50
    s32 field_0x58; // 0x58

    // Slots 3 to 11, in the Wii vtable's order, after IConsoleUnknown's three. Only the ones
    // written here have bodies.
    virtual void GetDataID() const;
    virtual int LoadFromDataID(const ObjectDataID &a);
    virtual int LoadFromIndex(u32 a, int b);
    virtual int SaveDataByID(const ObjectDataID &a);
    virtual int GetResourceName(StringBuffer &name) const;
    virtual int SetResourceName(const StringBuffer &name);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 a, int b);
    virtual ~QuickDataSoundInfo();
    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
};

#endif
