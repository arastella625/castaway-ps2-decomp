#ifndef ENGINE_CORE_EMEMORYCARD_H
#define ENGINE_CORE_EMEMORYCARD_H

#include "common/types.h"
#include "game/SimsMemCardWrap.h"

class ERBinary;

// Wii: EMC_SaveType, what a save holds: 1 the options, 2 the game. SimsMemCardWrap::Init gives
// each its size. Not to be included by EEngine.cpp, which has its own short view of the class.
typedef int EMC_SaveType;

// Wii: EMemoryCard, the memory card interface. Slots in the Wii's order and with its names;
// SimsMemCardWrap calls the ones it shares with its Wii version at the same places. The results
// are EMC_OpStatus values, 1 for success.
class EMemoryCard {
public:
    virtual ~EMemoryCard();
    virtual int Init() = 0;
    virtual int UnInit() = 0;
    virtual int OpenForIO(const char *file, const MemoryDevicePort_t &port) = 0;
    virtual int CloseForIO(const char *file, const MemoryDevicePort_t &port) = 0;
    virtual int GetFileRefCount(const char *file, const MemoryDevicePort_t &port) = 0;
    virtual int LoadDataChunkS(const char *file, const MemoryDevicePort_t &port, u32 a, u32 b, void *data) = 0;
    virtual int LoadDataS(const char *file, const MemoryDevicePort_t &port, u32 a, void *data) = 0;
    virtual int SaveDataS(const char *file, const MemoryDevicePort_t &port, u32 a, const void *data) = 0;
    virtual int SaveDataChunkS(const char *file, const MemoryDevicePort_t &port, u32 a, u32 b, const void *data) = 0;
    virtual int DeleteDataS(const char *file, const MemoryDevicePort_t &port) = 0;
    virtual int CreateFileS(const char *file, const MemoryDevicePort_t &port, u32 size) = 0;
    virtual int FormatCardS(MemoryDevice_t device) = 0;
    virtual int UnFormatCardS(MemoryDevice_t device) = 0;
    virtual void SetMemCardCopyProtection(const MemoryDevicePort_t &port) = 0;
    // The two IsSpaceAvailable, in the compiler's order for overloads, which is not checked.
    virtual int IsSpaceAvailableForSize(MemoryDevice_t device, u32 size, bool &available) = 0;
    virtual int IsSpaceAvailable(MemoryDevice_t device, EMC_SaveType type, bool &available) = 0;
    virtual int PollCards(bool a) = 0;
    virtual int IsPolledCardAvailable(const MemoryDevicePort_t &port) = 0;
    virtual bool IsCardAvailable(MemoryDevice_t device) = 0;
    virtual bool IsWrongDevice(MemoryDevice_t device) = 0;
    virtual int IsCardFormated(MemoryDevice_t device, bool &formatted) = 0;
    virtual void SetupSaveTypes(EMC_SaveType type, u32 size) = 0;
    virtual void SetGameCode(const char *code) = 0;
    virtual int DoesFileExist(const char *file, const MemoryDevicePort_t &port, bool &exists) = 0;
};

extern EMemoryCard *_pMemoryCard; // 0x4A3F20

// The PS2's one memory card object, called directly for what only it has. Names ours; the
// class's own name is not known, and its overrides of EMemoryCard are not declared.
class EPs2MemoryCard {
public:
    // Wii: InvalidatePS2SavedGame deletes a save's icon.sys, so the browser won't list it.
    int DeleteFile(const char *file, const MemoryDevicePort_t &port);                    // 0x4232E8
    int FinishSave(const MemoryDevicePort_t &port, EMC_SaveType type, const char *file); // 0x4252D0
    // The browser's icon.sys and the three icons it shows: still, copying and deleting.
    void SetIcons(EMC_SaveType type, ERBinary *sys, ERBinary *icon, ERBinary *copyIcon, ERBinary *deleteIcon); // 0x435618
};

extern EPs2MemoryCard g_memoryCard; // 0x595EA8  name ours

#endif
