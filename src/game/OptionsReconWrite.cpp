#include "game/ui/core/OptionsRecon.h"
#include "engine/manager/EControllerManager.h"
#include "game/cas/CasUtils.h"
#include "game/simulator/core/MemoryCardCache.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core2/HandleNode.h"

// Wii: the ReconSaveObject that streams an object into a block of its own.
template <class T>
Memory::HandleNode *ReconSaveObject(T *object, int type, int version);

// What the config file on the card holds, name ours.
struct ConfigFile {
    u32 mChecksum;       // 0x00  of mData
    u32 mVersion;        // 0x04
    char mData[0x1ff8];  // 0x08
};

// Wii's name. 1 is success.
int OptionsRecon::WriteOut()
{
    ConfigFile *config = (ConfigFile *)ResourceHeap()->MallocAlignedWrapper(sizeof(ConfigFile), 0x20, 0, 0);
    memset(config->mData, 0, sizeof(config->mData));
    Memory::HandleNode *node = ReconSaveObject(this, 0, 0xd);
    int size = 0;
    void *data = node->mData;
    if (node)
        size = node->mSize;
    memcpy(config->mData, data, size);
    Memory::HFree(node);
    config->mChecksum = EChecksum::Compute((const void *)config->mData, sizeof(config->mData));
    config->mVersion = MemoryCardCache::GetCurrentBuildVerNum(0x42, 8, 9, 0);
    int result = Globs::pNghResFile->GetMemoryCardCache()->PutConfig((const char *)config, sizeof(ConfigFile));
    _pCtrlMan->Flush();
    ResourceHeap()->Free(config);
    return result;
}
