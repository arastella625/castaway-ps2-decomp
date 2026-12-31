#include "engine/manager/EPS2ControllerManager.h"
#include "base/core/EThreadMutexInline.h"
#include "common/EVec2Length.h"
#include "base/ngc/ESemaphore.h"
#include "base/ngc/ESleep.h"
#include "engine/utility/PadLibrary.h"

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

// The renderer's object. Only the semaphore that wakes this thread each frame is placed.
struct EPS2Renderer {
    u8 pad_0x0[0x3c];
    ESemaphore mFrame; // 0x3c

    void WaitForFrame() { mFrame.Acquire(0xFFFFFFFF); }
};
extern EPS2Renderer g_ps2Renderer; // 0x596D50
extern volatile bool g_powerButtonPressed; // 0x4A0720
extern volatile bool g_backgroundSaveInProgress;    // 0x49FDF0  set around a save
void PowerOff();                   // 0x433470  unmounts the hard disk and never returns
void func_0035C488(int, int);

// Locks through a pointer, so the calls are virtual. Our names.
static inline void Lock(ESyncObject *lock)
{
    lock->Acquire(0xFFFFFFFF);
}

static inline void Unlock(ESyncObject *lock)
{
    lock->Release();
}

inline EPS2Controller::EPS2Controller()
{
    mSlot = -1;
    mPort = -1;
    mCentre[1][1] = 0;
    mCentre[1][0] = 0;
    mCentre[0][1] = 0;
    mCentre[0][0] = 0;
    mLast[1][1] = 0;
    mLast[1][0] = 0;
    mLast[0][1] = 0;
    mLast[0][0] = 0;
    mStill[1] = 0;
    mStill[0] = 0;
}

bool EPS2ControllerManager::Init()
{
    bool ok = EControllerManager::Init();
    if (ok) {
        scePadInit(0);
        mData = (u8 *)MainHeap()->MallocAlignedWrapper(0x20, 0x40, 0, 0);
        g_ps2Controllers = (EPS2Controller **)_ctrlPads;
        EPS2Controller::Place place;
        for (int i = 0; i < 2; i++) {
            _ctrlPads[i] = new EPS2Controller;
            place.mPort = i;
            place.mSlot = 0;
            g_ps2Controllers[i]->Create(&place);
        }
        mQueue.Create(32);
        ok = StartThread();
    }
    return ok;
}

void EPS2ControllerManager::Shutdown()
{
    FlushMessages();
    StopThread();
    for (int i = 0; i < 2; i++) {
        g_ps2Controllers[i]->Close();
        delete g_ps2Controllers[i];
    }
    scePadEnd();
    for (int i = 1; i >= 0; i--)
        ;
    EControllerManager::Shutdown();
}

void EPS2ControllerManager::ReadPads()
{
    for (int i = 0; i < 2; i++) {
        if (g_ps2Controllers[i]->IsStable()) {
            g_ps2Controllers[i]->Read(mData);
            Lock(&mMutex);
            g_ps2Controllers[i]->Process(mData);
            Unlock(&mMutex);
        } else {
            Lock(&mMutex);
            g_ps2Controllers[i]->ClearAllData();
            Unlock(&mMutex);
        }
    }
}

void EPS2ControllerManager::Update()
{
    ESyncObject *lock = &mMutex;
    lock->Acquire(0xFFFFFFFF);
    EControllerManager::Update();
    lock->Release();
}

bool EPS2ControllerManager::StartThread()
{
    bool started = false;
    EThread *thread = this;
    thread->mName = "Ps2ControllerUpdate";
    if (thread->Create(90, 0x4000, 0)) {
        thread->Start();
        started = true;
    }
    func_0035C488(0, 0);
    return started;
}

void EPS2ControllerManager::StopThread()
{
    mQueue.Destroy();
    Suspend();
    Destroy();
}


void EPS2ControllerManager::Main()
{
    while (true) {
        g_ps2Renderer.WaitForFrame();
        if (g_powerButtonPressed && !g_backgroundSaveInProgress)
            PowerOff();
        CheckModes();
        ReadPads();
        HandleMessage();
    }
}

void EPS2ControllerManager::CheckModes()
{
    for (int i = 0; i < 2; i++) {
        Lock(&mMutex);
        g_ps2Controllers[i]->CheckMode();
        Unlock(&mMutex);
    }
}

void EPS2ControllerManager::Flush()
{
    Lock(&mMutex);
    for (int i = 0; i < 2; i++)
        g_ps2Controllers[i]->Flush();
    Unlock(&mMutex);
}

EPS2Controller::~EPS2Controller()
{
}

bool EPS2Controller::Create(Place *place)
{
    mBuffer = MainHeap()->MallocAlignedWrapper(0x100, 0x40, 0, 0);
    bool opened = scePadPortOpen(place->mPort, place->mSlot, mBuffer) == 1;
    mPort = place->mPort;
    mSlot = place->mSlot;
    mFlushed = false;
    mMotorsReady = false;
    return opened;
}

void EPS2Controller::Update()
{
    if (!mFlushed)
        EController::Update();
    mFlushed = true;
}

void EPS2Controller::CheckMode()
{
    if (mMotorsReady)
        return;
    mStatus = 1;
    int state = scePadGetState(mPort, mSlot);
    if (state == 0) {
        mStatus &= ~1;
    } else if (state == 6 || state == 2) {
        if (scePadInfoMode(mPort, mSlot, 1, -1) != 7)
            scePadSetMainMode(mPort, mSlot, 1, 3);
        else
            mStatus |= 2;
    }
    if (mStatus & 2) {
        if (scePadInfoMode(mPort, mSlot, 1, 0) == 7)
            mStatus |= 4;
    }
}

void EPS2Controller::Read(u8 *data)
{
    if (scePadRead(mPort, mSlot, data))
        mHasData = true;
    else
        mHasData = false;
}

// One frame's data: the sticks also count as buttons, bits 16 to 23.
void EPS2Controller::Process(u8 *data)
{
    if (mFlushed) {
        ResetData((mStatus >> 1) & 1);
        mFlushed = false;
    }
    if (mHasData) {
        u32 buttons = ((data[2] << 8) | data[3]) ^ 0xFFFF;
        f32 stick[2];
        int raw[2];
        raw[0] = data[6];
        raw[1] = data[7];
        ReadStick(&data[6], mCentre[0], stick);
        // The game's slip: this was never set, so left and down depend on what the caller left.
        f32 low;
        low *= 1.5f;
        f32 right = 0.0f;
        if (stick[0] > 0.09375f)
            right = stick[0];
        f32 left = 0.0f;
        if (stick[0] < low)
            left = -stick[0];
        f32 up = 0.0f;
        if (stick[1] > 0.09375f)
            up = stick[1];
        f32 down = 0.0f;
        if (stick[1] < low)
            down = -stick[1];
        // A direction counts only when the other axis is not twice as far out.
        if (right * 2.0f < up)
            right = 0.0f;
        if (left * 2.0f < up)
            left = 0.0f;
        if (right * 2.0f < down)
            right = 0.0f;
        if (left * 2.0f < down)
            left = 0.0f;
        if (up * 2.0f < right)
            up = 0.0f;
        if (down * 2.0f < right)
            down = 0.0f;
        if (up * 2.0f < left)
            up = 0.0f;
        if (down * 2.0f < left)
            down = 0.0f;
        if (up != 0.0f)
            buttons |= 0x10000;
        if (down != 0.0f)
            buttons |= 0x40000;
        if (right != 0.0f)
            buttons |= 0x20000;
        if (left != 0.0f)
            buttons |= 0x80000;
        UpdateStickData(0, 0, stick[0]);
        UpdateStickData(0, 1, stick[1]);
        UpdateCentre(0, data[6], data[7]);
        ReadStick(&data[4], mCentre[1], stick);
        if (stick[0] > 0.0625f)
            buttons |= 0x200000;
        else if (stick[0] < -8.0f / 127.0f)
            buttons |= 0x800000;
        if (stick[1] > 0.0625f)
            buttons |= 0x100000;
        else if (stick[1] < -8.0f / 127.0f)
            buttons |= 0x400000;
        UpdateStickData(1, 0, stick[0]);
        UpdateStickData(1, 1, stick[1]);
        UpdateCentre(1, data[4], data[5]);
        if (field_0x1ac)
            buttons = field_0x1b0;
        UpdateButtonData(buttons);
    } else {
        ClearAllData();
    }
}

void EPS2Controller::Close()
{
    scePadPortClose(mPort, mSlot);
    MainHeap()->Free(mBuffer);
}

// A stick that rests near the middle for eight frames gives the centre to measure from.
void EPS2Controller::UpdateCentre(int stick, int x, int y)
{
    x -= 127;
    y -= 127;
    int moveX = x - mLast[stick][0];
    int moveY = y - mLast[stick][1];
    if (x * x + y * y < 48 * 48 && moveX * moveX + moveY * moveY < 65) {
        if (++mStill[stick] > 8) {
            mStill[stick] = 0;
            mCentre[stick][0] = mLast[stick][0] + moveX / 2;
            mCentre[stick][1] = mLast[stick][1] + moveY / 2;
        }
    } else {
        mStill[stick] = 0;
    }
    mLast[stick][0] = x;
    mLast[stick][1] = y;
}

void EPS2Controller::ReadStick(const u8 *data, const int *, f32 *stick)
{
    int value = data[0] - 127;
    int range = value < 0 ? 127 : 128;
    f32 x = (f32)value
            / (f32)range;
    value = data[1] - 127;
    range = value < 0 ? 127 : 128;
    f32 y = (f32)value
            / (f32)range;
    EVec2 pos(x, y);
    f32 length = Mag(pos);
    if (length > 1.0f)
        length = 1.0f;
    if (length < 0.375f) {
        stick[0] = stick[1] = 0.0f;
        return;
    }
    length -= 0.375f;
    length *= 1.6f;
    if (length > 1.0f)
        length = 1.0f;
    Normalize(pos);
    pos *= length;
    stick[0] = pos.x;
    stick[1] = -pos.y;
}
