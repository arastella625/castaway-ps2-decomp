#ifndef GAME_SIMULATOR_CORE_NEIGHBORHOODCUSTOMCHAR_H
#define GAME_SIMULATOR_CORE_NEIGHBORHOODCUSTOMCHAR_H

// The vtable stays an external symbol, so the rebuild links to the game's copy at 0x4BC298.
#pragma interface

#include "common/eastl.h"
#include "common/types.h"

class CasSimDescription;
class Neighbor;

// Wii: ENeighborhoodCustomChar, a Sim on its own, apart from any neighbourhood: how it looks, and
// the person data that Neighbor's LoadFromCharacter and SaveToCharacter move. 0x40 bytes.
class ENeighborhoodCustomChar {
public:
    CasSimDescription *mSimDescription;                                        // 0x00  owned
    eastl::map<int, s16, eastl::less<int>, eastl::allocator> mPersonData;      // 0x04  by index
    class ETexture *mThumbnailTexture; // 0x20  Wii: Get/SetThumbnailTexture
    u32 field_0x24[4]; // 0x24  the constructor zeroes them
    // Set while a Create-a-Family slot holds a Sim: GameData::SaveCreateAFamily tests it, and
    // CAFTarget::Update clears it where the Wii calls SetSimInSlot(false).
    int mInSlot;       // 0x34
    int mNewSimInSlot; // 0x38  Wii SetNewSimInSlot (CAFTarget::SaveNewCharacter)

    ENeighborhoodCustomChar();           // 0x250860
    int IsSimInSlot() const { return mInSlot; } // Wii's name
    void SetSimInSlot(bool in) { mInSlot = in; } // Wii's name
    // Wii's names, inlined on PS2 (CAFTarget::SaveCharToFamilySlot and CASTargetTSC6's twin).
    void SetNeighborData(int index, s16 value) { mPersonData[index] = value; }
    void SetThumbnailTexture(class ETexture *texture) { mThumbnailTexture = texture; }
    int GetNeighborID() const { return field_0x24[1]; } // 0x28
    virtual ~ENeighborhoodCustomChar();  // 0x250928
    // Takes the description over and deletes the one it had.
    void SetCustomSimDescription(CasSimDescription *description); // 0x2509A8
    CasSimDescription *GetCustomSimDescription();                 // 0x2509F8
    // Both ends of the range are copied. Nothing is copied when `last` is past 0x30.
    void CopyFromNeighborData(Neighbor *neighbor, int first, int last); // 0x250A00
    void CopyToNeighborData(Neighbor *neighbor, int first, int last);   // 0x250B40
};

#endif
