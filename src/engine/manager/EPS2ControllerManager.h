#ifndef ENGINE_MANAGER_EPS2CONTROLLERMANAGER_H
#define ENGINE_MANAGER_EPS2CONTROLLERMANAGER_H

#pragma interface

#include "common/types.h"
#include "base/core/EMsgQueue.h"
#include "base/core/EThreadMutex.h"
#include "base/ngc/EThread.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "engine/utility/EVibrate.h"

// The PS2's pad, the Wii's ENgcController. Our names. PS2 vtable 0x503498.
class EPS2Controller : public EController {
public:
    // What Create is given.
    struct Place {
        int mPort;     // 0x0
        int mSlot;     // 0x4
        int field_0x8; // 0x8

        Place() : mPort(-1), mSlot(-1), field_0x8(0) {}
    };

    void *mBuffer;     // 0x20c  the pad library's
    int mPort;         // 0x210
    int mSlot;         // 0x214
    int mCentre[2][2]; // 0x218  per stick: where it rests, less 127
    int mLast[2][2];   // 0x228  the last frame's reading, less 127
    int mStill[2];     // 0x238  frames each stick has hardly moved near its centre
    bool mHasData;     // 0x240
    bool mFlushed;     // 0x244  the game has used this frame's state
    bool mMotorsReady; // 0x248

    EPS2Controller();
    virtual ~EPS2Controller();         // 0x4326F8
    virtual void Update();             // 0x4327A0
    virtual bool Create(Place *place); // 0x432720
    virtual void CheckMode();          // 0x4327E0  switches a new pad to analog
    virtual void Read(u8 *data);       // 0x4328C8
    virtual void Process(u8 *data);    // 0x417158
    virtual void Close();              // 0x432910

    void UpdateCentre(int stick, int x, int y); // 0x417488
    // A stick's two bytes as -1 to 1 each, with a dead zone in the middle.
    void ReadStick(const u8 *data, const int *centre, f32 *stick); // 0x417568
};

// The two pads as this class sees them.
extern EPS2Controller **g_ps2Controllers; // 0x4A067C

// The PS2's controller manager, the Wii's ENgcControllerManager. It owns the thread that talks to
// the pads: the game posts messages and the thread works through them. No Wii class has this
// part, so every name here is ours.
// PS2 vtable 0x503450, with EThread's part at 0x503430.
class EPS2ControllerManager : public EControllerManager, public EThread { // EThread at 0x0c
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

    u8 *mData;         // 0x30  what the pad library reads into
    EMutex mMutex;     // 0x34
    EMutex mPoolMutex; // 0x4c
    MessagePool mPool; // 0x64
    EMsgQueue mQueue;  // 0x70

    EPS2ControllerManager();
    virtual ~EPS2ControllerManager(); // 0x4329A8
    virtual void Update();            // 0x432A98
    virtual bool Init();              // 0x4176E8
    virtual void Shutdown();          // 0x417860
    virtual void Flush();             // 0x432CF8
    virtual void CheckModes();        // 0x432C48
    virtual void ReadPads();          // 0x417940
    virtual void Main();              // 0x432BB0  once a frame: the pads, then a message

    bool StartThread(); // 0x432B00
    void StopThread();  // 0x432B70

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

#endif
