#ifndef ENGINE_CORE_EMEMORYCARD_H
#define ENGINE_CORE_EMEMORYCARD_H

#include "common/types.h"

struct MemoryDevicePort_t;

// Wii: EMemoryCard, the memory card interface. The slots are in the Wii vtable's order; the ones
// numbered here are only as many as the save code needs. Each returns 1 for success.
class EMemoryCard {
public:
    virtual ~EMemoryCard();
    virtual int Init() = 0; // Wii: InitMemoryCard
    virtual void Slot2() = 0;
    virtual int OpenForIO(const char *name, const MemoryDevicePort_t &port) = 0;
    virtual int CloseForIO(const char *name, const MemoryDevicePort_t &port) = 0;
    virtual int GetFileRefCount(const char *name, const MemoryDevicePort_t &port) = 0;
    virtual int LoadDataChunkS(const char *name, const MemoryDevicePort_t &port, u32 size, u32 offset,
                               void *data) = 0;
    virtual int LoadDataS(const char *name, const MemoryDevicePort_t &port, u32 size, void *data) = 0;
    virtual int SaveDataS(const char *name, const MemoryDevicePort_t &port, u32 size,
                          const void *data) = 0;
    virtual int SaveDataChunkS(const char *name, const MemoryDevicePort_t &port, u32 size, u32 offset,
                               const void *data) = 0;
    virtual int DeleteDataS(const char *name, const MemoryDevicePort_t &port) = 0;
    virtual int CreateFileS(const char *name, const MemoryDevicePort_t &port, u32 size) = 0;
    virtual void Slot12() = 0;
    virtual void Slot13() = 0;
    virtual void SetMemCardCopyProtection(const MemoryDevicePort_t &port) = 0;
};

extern EMemoryCard *_pMemoryCard; // 0x4A3F20

#endif
