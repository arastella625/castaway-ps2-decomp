#ifndef GAME_SIMSMEMCARDWRAP_H
#define GAME_SIMSMEMCARDWRAP_H

#include "common/types.h"

// Wii: MemoryDevice_t and MemorySaveNum_t, the two halves of a save location.
// MUStatesTransitionSaveExistingGame passes 0x1BC and 0x14D; SaveGame treats device 0x1BC
// as the memory card cache.
enum MemoryDevice_t { MEMORY_DEVICE_0 };
enum MemorySaveNum_t { MEMORY_SAVE_NUM_0 };

// Wii: MemoryDevicePort_t.
struct MemoryDevicePort_t {
    MemoryDevice_t mDevice;   // 0x00
    MemorySaveNum_t mSaveNum; // 0x04

    // Reset comes after it, so this calls the copy at 0x2B8D88.
    MemoryDevicePort_t() { Reset(); }
    MemoryDevicePort_t(MemoryDevice_t device, MemorySaveNum_t saveNum)
    {
        mDevice = device;
        mSaveNum = saveNum;
    }
    // Wii's: 0xFF in either half means none chosen.
    void Reset();
};

#ifndef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
inline
#endif
void MemoryDevicePort_t::Reset()
{
    mDevice = (MemoryDevice_t)0xff;
    mSaveNum = (MemorySaveNum_t)0xff;
}

// Wii: SimsMemCardWrap, the game's save and load calls (game/unity).
class SimsMemCardWrap {
public:
    static void Init(); // 0x33C348
    // 0x33C7A8: no name in the list, but the body is the Wii's: it tests the port's device
    // against 0x1BC, checks author mode (the word at _gd+0xC0) and the flag before
    // HoodManager::ResetToPristine, then saves to the memory card cache.
    static int SaveGame(const MemoryDevicePort_t &port, bool a);
    static int LoadGame(const MemoryDevicePort_t &port); // 0x33C638
    // Wii: LoadHouse(int), called with the current lot (MUStatesLoadHouse::Update).
    static int LoadHouse(int lot); // 0x34F598
    // Both return the result code; 1 is success. The flag is a byte on Wii.
    static int IsCardInSlot(MemoryDevice_t device, bool &present);            // 0x34F260
    static int HasSavedGame(const MemoryDevicePort_t &port, bool &present);   // 0x34F340
    // Names ours, after the message LoadGameTarget and SaveGameTarget show for each answer. -1
    // is a removed card.
    static int IsFormatted(MemoryDevice_t device, bool &formatted);            // 0x34F2A8
    static int IsDamaged(const MemoryDevicePort_t &port, bool &damaged);       // 0x34F2E0
    static int IsCorrupt(const MemoryDevicePort_t &port, bool &corrupt);       // 0x33C520
    static int IsWrongSavedGame(const MemoryDevicePort_t &port, bool &wrong);  // 0x34F380
    // `lacking` gets 1 for folders and 2 for files, SaveGameTarget's NoSpaceType.
    static int HasSpace(MemoryDevice_t device, bool &enough, int *lacking);    // 0x34F430
    static int Format(MemoryDevice_t device);                                  // 0x34F4C8
    static int DeleteSavedGame(const MemoryDevicePort_t &port);                // 0x34F520
};

#endif
