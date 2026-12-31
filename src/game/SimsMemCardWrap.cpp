#include "game/SimsMemCardWrap.h"
#include "common/EGlobal.h"
#include "engine/core/EApp.h"
#include "engine/core/EEngine.h"
#include "engine/core/EMemoryCard.h"
#include "engine/manager/EBinaryManager.h"
#include "engine/resource/ERBinary.h"
#include "game/GameData.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/MemoryCardCache.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/ui/core/OptionsRecon.h"

// The save's icon.sys, up to the names of its three icon files. Names ours.
struct IconSys {
    u8 pad_0x0[0x104];
    char mIcon[0x40];       // 0x104
    char mCopyIcon[0x40];   // 0x144
    char mDeleteIcon[0x40]; // 0x184
};

extern u32 s_iconSpace; // 0x49AE04  bytes the icons and the directory take. Name ours

// Writes the lot's name into the icon.sys the save will get. Name ours.
void SetSaveTitle(const MemoryDevicePort_t &port); // 0x33C1A8
u32 GetSpaceRequiredForSave();                     // 0x34F560  Wii's name

static inline u32 Kilobytes(const ERBinary *file)
{
    return (file->mSize + 0x3ff) >> 10;
}

void SimsMemCardWrap::Init()
{
    _pMemoryCard->SetGameCode("BASLUS-21664");
    _pMemoryCard->SetupSaveTypes(1, 0x2000);
    _pMemoryCard->SetupSaveTypes(2, MemoryCardCache::GetTotalSaveGameSize());
    ERBinary *sys = (ERBinary *)_binaryman.AddRef(0x5B515E94, 0, 0);
    if (sys) {
        IconSys *names = (IconSys *)sys->mData;
        ERBinary *icon = (ERBinary *)_binaryman.AddRef(names->mIcon, 0, 0);
        ERBinary *copyIcon = (ERBinary *)_binaryman.AddRef(names->mCopyIcon, 0, 0);
        ERBinary *deleteIcon = (ERBinary *)_binaryman.AddRef(names->mDeleteIcon, 0, 0);
        if (icon && copyIcon && deleteIcon) {
            s_iconSpace = (Kilobytes(icon) + Kilobytes(copyIcon) + Kilobytes(deleteIcon) + 8) << 10;
            g_memoryCard.SetIcons(2, sys, icon, copyIcon, deleteIcon);
            g_memoryCard.SetIcons(1, sys, icon, copyIcon, deleteIcon);
            icon->DelRef();
            copyIcon->DelRef();
            deleteIcon->DelRef();
        }
        sys->DelRef();
    }
    GetSpaceRequiredForSave();
}

// Wii: a function; inlined on PS2. The count is not looked at.
static inline void CheckForFileDescriptorLeaks(const char *file, const MemoryDevicePort_t &port)
{
    _pMemoryCard->GetFileRefCount(file, port);
}

// Wii: SimsMemCardWrap::SaveConfigFile, inlined on PS2.
static inline int SaveConfigFile(const MemoryDevicePort_t &port)
{
    int status = _globals.mOptionsRecon->WriteOut();
    if (status != 1)
        g_memoryCard.DeleteFile("icon.sys", port);
    return status;
}

// Out of line at 0x34D818; inlined below.
inline OptionsRecon::OptionsRecon()
{
    ResetToDefaults();
}

// Wii: a function of this name; inlined on PS2.
static inline bool IsConfigFileValid(const MemoryDevicePort_t &port, OptionsRecon &options)
{
    return options.ReadIn(port) == 1;
}

int SimsMemCardWrap::LoadGame(const MemoryDevicePort_t &port)
{
    int status = MemoryCardCache::LoadMemoryCardToCache(port);
    if (status == 1) {
        OptionsRecon options;
        if (IsConfigFileValid(port, options)) {
            status = Globs::pNghResFile->LoadFromMemoryCardCache();
            if (status == 1)
                *_globals.mOptionsRecon = options;
        } else {
            status = -4;
        }
        CheckForFileDescriptorLeaks(NghResFile::s_saveFileName, port);
    }
    return status;
}

#ifdef NON_MATCHING
// 14 of 103 words differ, all from one pair: the game has toCard in s3 and `a` in s4, ours the
// other way round. The do { } while (0) puts the constant 1, the status and the port right. Tried:
// toCard as an int, ?:, an inline function and an if/else; its tests nested, twice and in blocks
// of their own; early returns; the DeleteFile result in five forms.
// Name ours. SaveGame's devices: 0x1BC is the copy kept in memory, 2 the host's disk.
static inline bool IsHost(const MemoryDevicePort_t &port) { return port.mDevice == 2; }

int SimsMemCardWrap::SaveGame(const MemoryDevicePort_t &port, bool a)
{
    int status = 1;
    bool toCard = false;
    if (port.mDevice != 0x1bc)
        toCard = true;
    if (toCard && !IsHost(port)) {
        int result = g_memoryCard.DeleteFile("icon.sys", port);
        if (result == -7)
            result = status;
        status = result;
        if (status != 1)
            return status;
    }
    SetSaveTitle(port);
    GetNeighborhood()->Save(Globs::pNghResFile, GetSaveFileVersion());
    if (_gd.IsAuthorMode() || a) {
        if (!HoodManager::ResetToPristine())
            return 0;
    }
    status = Globs::pNghResFile->SaveToMemoryCardCache();
    do {
        if (status != 1)
            break;
        status = SaveConfigFile(port);
        CheckForFileDescriptorLeaks(NghResFile::s_saveFileName, port);
        if (!toCard)
            return status;
        status = MemoryCardCache::SaveMemoryCardCacheToCard(port);
        if (status != 1)
            return status;
        return g_memoryCard.FinishSave(port, 2, NghResFile::s_saveFileName);
    } while (0);
    return status;
}
#endif

int SimsMemCardWrap::LoadHouse(int lot)
{
    int status = 0;
    if (_pApp->mGameState == OVERALL_GAME_STATE_NONE) {
        if (!_gd.IsAuthorMode())
            Globs::pNghResFile->FlushAllHouseContents();
        status = Globs::pNghResFile->LoadHouseContents(lot, 0, false);
    }
    _pEngine->field_0xc = true; // Wii: SetResetAllowed
    return status;
}

int SimsMemCardWrap::IsCardInSlot(MemoryDevice_t device, bool &present)
{
    present = _pMemoryCard->IsCardAvailable(device);
    return 1;
}

int SimsMemCardWrap::HasSavedGame(const MemoryDevicePort_t &port, bool &present)
{
    return _pMemoryCard->DoesFileExist(NghResFile::s_saveFileName, port, present);
}
