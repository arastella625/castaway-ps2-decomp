#include "engine/manager/EPS2ControllerManager.h"
#include "base/core/EThreadMutexInline.h"
#include "base/ngc/ESemaphore.h"
#include "base/ngc/ESleep.h"

inline void *EPS2ControllerManager::Message::operator new(unsigned int size)
{
    EPS2ControllerManager *manager = &g_controllerManager;
    EMutexLock lock(&manager->mPoolMutex);
    return manager->mPool.Alloc();
}

inline void EPS2ControllerManager::Message::operator delete(void *block)
{
    EPS2ControllerManager *manager = &g_controllerManager;
    EMutexLock lock(&manager->mPoolMutex);
    manager->mPool.Free((Message *)block);
}

// Whether the queue is full. Our name.
static inline bool IsFull(EMsgQueue *queue)
{
    return queue->GetCount() == queue->mCapacity;
}

// Sends when the queue has room, looking once a millisecond.
inline void EPS2ControllerManager::PostInline(Message *message)
{
    mQueue.GetCount();
    ESleep sleep;
    while (IsFull(&mQueue))
        sleep.Sleep(1);
    mQueue.Send((u32)message, true);
}

// Waits until the thread has worked through everything posted so far.
void EPS2ControllerManager::FlushMessages()
{
    ESemaphore done;
    done.Create(1, 0);
    Message *message = new Message;
    message->mType = MESSAGE_FLUSH;
    message->mDone = &done;
    Post(message);
    done.Acquire(0xFFFFFFFF);
    done.Destroy();
}

void EPS2ControllerManager::HandleMessage()
{
    Message *received;
    if (mQueue.Receive((u32 *)&received, false)) {
        Message *message = received;
        switch (message->mType) {
        case MESSAGE_FLUSH: {
            ESemaphore *done = message->mDone;
            if (done->GetCount() < done->GetMaxCount())
                done->ESemaphore::Release();
            break;
        }
        case MESSAGE_SET_UP_MOTORS:
            if (message->mPad->SetUp())
                ((EPS2Controller *)GetController(message->mPad->mPort))->mMotorsReady = true;
            break;
        case MESSAGE_CLEAR_MOTORS:
            message->mPad->Clear();
            break;
        case MESSAGE_CHECK_MOTORS:
            if (message->mPad->Check())
                ((EPS2Controller *)GetController(message->mPad->mPort))->mMotorsReady = false;
            break;
        case MESSAGE_PAUSE_MOTORS:
            message->mPad->Pause();
            break;
        case MESSAGE_RESUME_MOTORS:
            message->mPad->Resume();
            break;
        case MESSAGE_RUN_MOTOR_ONE:
            message->mPad->RunMotorOne(message->mLow, message->mHigh);
            break;
        case MESSAGE_RUN_MOTOR_TWO:
            message->mPad->RunMotorTwo(message->mLow, message->mHigh);
            break;
        case MESSAGE_RUN_MOTORS:
            message->mPad->RunMotors(message->mLow, message->mHigh, message->mLowTime, message->mHighTime);
            break;
        case MESSAGE_STOP_MOTOR_ONE:
            message->mPad->StopMotorOne();
            break;
        case MESSAGE_STOP_MOTOR_TWO:
            message->mPad->StopMotorTwo();
            break;
        case MESSAGE_STOP_MOTORS:
            message->mPad->StopMotors();
            break;
        }
        delete message;
    }
}

void EPS2ControllerManager::SetUpMotors(EVibrate::PadState *pad)
{
    Message *message = new Message;
    message->mType = MESSAGE_SET_UP_MOTORS;
    message->mPad = pad;
    PostInline(message);
}

void EPS2ControllerManager::ClearMotors(EVibrate::PadState *pad)
{
    Message *message = new Message;
    message->mType = MESSAGE_CLEAR_MOTORS;
    message->mPad = pad;
    PostInline(message);
}

void EPS2ControllerManager::CheckMotors(EVibrate::PadState *pad)
{
    Message *message = new Message;
    message->mType = MESSAGE_CHECK_MOTORS;
    message->mPad = pad;
    PostInline(message);
}

void EPS2ControllerManager::RunMotors(EVibrate::PadState *pad, f32 low, f32 high, f32 lowTime, f32 highTime)
{
    Message *message = new Message;
    message->mType = MESSAGE_RUN_MOTORS;
    message->mPad = pad;
    message->mLow = low;
    message->mHigh = high;
    message->mLowTime = lowTime;
    message->mHighTime = highTime;
    PostInline(message);
}

void EPS2ControllerManager::StopMotorOne(EVibrate::PadState *pad)
{
    Message *message = new Message;
    message->mType = MESSAGE_STOP_MOTOR_ONE;
    message->mPad = pad;
    PostInline(message);
}

void EPS2ControllerManager::StopMotorTwo(EVibrate::PadState *pad)
{
    Message *message = new Message;
    message->mType = MESSAGE_STOP_MOTOR_TWO;
    message->mPad = pad;
    PostInline(message);
}

void EPS2ControllerManager::StopMotors(EVibrate::PadState *pad)
{
    Message *message = new Message;
    message->mType = MESSAGE_STOP_MOTORS;
    message->mPad = pad;
    PostInline(message);
}

void EPS2ControllerManager::Post(Message *message)
{
    PostInline(message);
}
