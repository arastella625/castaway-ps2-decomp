#ifndef GAME_HOUSERECON_H
#define GAME_HOUSERECON_H

#include "common/types.h"
#include "game/simulator/utility/BString.h"

class ObjSelector;
class ReconBuffer;

// Wii: HRSelector, an object type as a house's save lists it. The Wii's offsets. Names ours.
struct HRSelector {
    int mGUID;              // 0x00
    int field_0x4;          // 0x04  these two from version 1 on
    int field_0x8;          // 0x08
    s16 mID;                // 0x0c  what the save's objects name the type by
    s16 field_0xe;          // 0x0e  from version 2 on, else -1
    BString mName;          // 0x10
    ObjSelector *mSelector; // 0x14  the type as the game knows it now, 0 when it is gone
    int mSkip;              // 0x18  set: writing leaves it out
};

// Wii: HouseRecon, the objects a house's save lists and their types. Names ours.
class HouseRecon {
public:
    struct Object {
        s16 mID;
        HRSelector *mSelector;
    };

    Object mObjects[0x1000];      // 0x00000
    int mNumObjects;              // 0x08000
    HRSelector mSelectors[0x800]; // 0x08004
    int mNumSelectors;            // 0x16004

    HouseRecon();  // 0x34B780
    ~HouseRecon(); // 0x34B800
    void LoadHouseData(class iResFile *file);              // 0x32D6D0  Wii's names, both
    void SaveHouseData(class iResFile *file, int version); // 0x32D820
};

// Wii: ObjectSaveIDTable, which reads the objects of a HouseRecon.
class ObjectSaveIDTable {
public:
    HouseRecon *mRecon;

    void DoStream(ReconBuffer *buffer, int version); // 0x34B608
    HRSelector *findHRSel(s16 id) const;             // 0x34B708
};

// Wii: ObjectSaveTypeTable3, which streams its types.
class ObjectSaveTypeTable3 {
public:
    HouseRecon *mRecon;

    void DoStream(ReconBuffer *buffer, int version); // 0x32D448
};

#endif
