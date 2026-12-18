#ifndef BASE_CORE_EMSGQUEUE_H
#define BASE_CORE_EMSGQUEUE_H

#include "common/types.h"
#include "base/ngc/ESemaphore.h"

// Wii: EMsgQueue (base/core), a fixed ring of message words guarded by two semaphores, one
// counting free slots and one counting messages. The Wii layout is the same with 0x18-byte
// semaphores, so each later field sits 8 bytes lower here.
class EMsgQueue {
public:
    ESemaphore mFreeSlots; // 0x00  Wii 0: created with (count, count)
    ESemaphore mMessages;  // 0x14  Wii 0x18: created with (count, 0)
    int mHead;             // 0x28  Wii 0x30
    int mTail;             // 0x2C  Wii 0x34
    int mCapacity;         // 0x30  Wii 0x38: count + 1 slots
    u32 *mBuffer;          // 0x34  Wii 0x3C
    bool mOwnsBuffer;      // 0x38  Wii 0x40 (a word: bool is four bytes on this compiler)
    int mSendCount;        // 0x3C  Wii 0x44: every message Send has queued
    u32 mMaxCount;         // 0x40  Wii 0x48: the most messages waiting at once

    EMsgQueue();            // 0x3DC510
    ~EMsgQueue();           // 0x3DC558
    bool Create(int count); // 0x3DC5C0
    void Destroy();         // 0x3DC6C0
    // Wii: Send(message, wait); the return type is unproven.
    bool Send(u32 message, bool wait); // 0x3DC718
    int GetCount();                    // 0x3DC888: the messages waiting
    // Wii: Receive(message, wait); false when nothing came.
    bool Receive(u32 *message, bool wait); // 0x3DC7E0
};

#endif
