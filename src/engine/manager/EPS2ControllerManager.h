#ifndef ENGINE_MANAGER_EPS2CONTROLLERMANAGER_H
#define ENGINE_MANAGER_EPS2CONTROLLERMANAGER_H

#include "common/types.h"
#include "base/core/EMsgQueue.h"
#include "base/core/EThreadMutex.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "engine/utility/EVibrate.h"

// The PS2's controller manager, the Wii's ENgcControllerManager. It owns the thread that talks to
// the pads: the game posts messages and the thread works through them. No Wii class has this
// part, so every name here is ours.
class EPS2ControllerManager : public EControllerManager {
public:
    enum MessageType {
        MESSAGE_FLUSH = 1,
        MESSAGE_SET_UP_MOTORS,
        MESSAGE_CLEAR_MOTORS,
        MESSAGE_CHECK_MOTORS,
        MESSAGE_PAUSE_MOTORS,
        MESSAGE_RESUME_MOTORS,
        MESSAGE_RUN_MOTOR_ONE,
        MESSAGE_RUN_MOTOR_TWO,
        MESSAGE_RUN_MOTORS,
        MESSAGE_STOP_MOTOR_ONE,
        MESSAGE_STOP_MOTOR_TWO,
        MESSAGE_STOP_MOTORS
    };

    struct Message {
        void *operator new(unsigned int size);
        void operator delete(void *block);

        int mType; // 0x00
        union {
            EVibrate::PadState *mPad; // 0x04
            ESemaphore *mDone;        // 0x04  MESSAGE_FLUSH
        };
        f32 mLow;      // 0x08
        f32 mHigh;     // 0x0c
        f32 mLowTime;  // 0x10
        f32 mHighTime; // 0x14
    };

    // Blocks of 32 messages. A free message's first word links it to the next one.
    struct MessagePool {
        struct Block {
            Block *mNext;          // 0x000
            Message mMessages[32]; // 0x004
        };

        int field_0x0;
        Block *mBlocks; // 0x4
        Message *mFree; // 0x8

        Message *AddBlock()
        {
            Block *block = (Block *)MainHeap()->MallocWrapper(sizeof(Block), 0);
            block->mNext = mBlocks;
            mBlocks = block;
            Message *message = block->mMessages;
            for (int i = 30; i >= 0; i--) {
                *(Message **)message = message + 1;
                message++;
            }
            *(Message **)message = mFree;
            mFree = block->mMessages;
            return block->mMessages;
        }
        Message *Alloc()
        {
            Message *message = mFree;
            if (!message)
                message = AddBlock();
            mFree = *(Message **)mFree;
            return message;
        }
        void Free(Message *message)
        {
            *(Message **)message = mFree;
            mFree = message;
        }
    };

    u8 pad_0xc[0x40];
    EMutex mPoolMutex; // 0x4c
    MessagePool mPool; // 0x64
    EMsgQueue mQueue;  // 0x70

    void FlushMessages();                                 // 0x417A88
    void HandleMessage();                                 // 0x417BD0
    void SetUpMotors(EVibrate::PadState *pad);            // 0x417DC8
    void ClearMotors(EVibrate::PadState *pad);            // 0x417F28
    void CheckMotors(EVibrate::PadState *pad);            // 0x418088
    void RunMotors(EVibrate::PadState *pad, f32 low, f32 high, f32 lowTime, f32 highTime); // 0x418208
    void StopMotorOne(EVibrate::PadState *pad);           // 0x4183A8
    void StopMotorTwo(EVibrate::PadState *pad);           // 0x418508
    void StopMotors(EVibrate::PadState *pad);             // 0x418668
    void Post(Message *message);                          // 0x432DA0
    inline void PostInline(Message *message);
};

extern EPS2ControllerManager g_controllerManager; // 0x594DF8

// The PS2's pad. Our name; only what HandleMessage sets is placed.
class EPS2Controller : public EController {
public:
    u8 pad_0x20c[0x3c];
    bool mMotorsReady; // 0x248
};

#endif
