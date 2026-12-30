#ifndef GAME_SIMULATOR_CORE_USERDATASAVELOAD_H
#define GAME_SIMULATOR_CORE_USERDATASAVELOAD_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasSimDescription.h"

class ReconBuffer;

// Wii: UserDataSaveLoad, a Sim's look kept with a relationship id (game/simulator/core). The
// Wii has a vptr at 0 and the fields at 4 and 8; PS2's DoStream reads them at 0 and 4. Only
// what DoStream proves is declared, so the size is open.
// The vtable stays an external symbol, so the rebuild links the game's copy.
#pragma interface

class UserDataSaveLoad {
public:
    int mRelationshipId;                // 0x00  a RelationshipTable row
    CasSimDescription *mSimDescription; // 0x04  Wii: GetSimDescription

    // Inlined where one is built (ResetToPristine).
    UserDataSaveLoad()
    {
        mRelationshipId = 0;
        mSimDescription = new CasSimDescription(false);
    }
    virtual ~UserDataSaveLoad() // 0x142FA0
    {
        delete mSimDescription;
        mSimDescription = 0;
    }

    // Streams the id and the description. On a read it then takes the Sim's first and last
    // name from the RelationshipTable row, when there is one.
    void DoStream(ReconBuffer *buffer, int version); // 0x21FBD0
    void SetSimDescription(CasSimDescription *description); // 0x134AE8, a local-tier name
};

#endif
