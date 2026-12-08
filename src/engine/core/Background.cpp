#include "engine/core/Background.h"

// Wii: a queue of 0x20 commands and a thread named "Background" with a 0x8000-byte stack from
// the main heap. The priority is 0x62 here, 0x19 on Wii. Through a named EThread pointer the
// base's address takes s0 and this s1, as in the game; through the inherited names, the
// other way round.
void BackgroundImpl::Init()
{
    mCommands.Create(0x20);
    EThread *thread = this;
    thread->mName = "Background";
    thread->Create(0x62, 0x8000, 0);
    thread->Start();
    mInitialized = 1;
}

bool BackgroundImpl::IsCallingThread()
{
    return EThread::IsCallingThread();
}

void BackgroundImpl::Shutdown()
{
    Flush();
    TerminateThread();
    mCommands.Destroy();
    mInitialized = 0;
    _pBackground = 0;
    EThread::Destroy();
}

void BackgroundImpl::TerminateThread()
{
    BackgroundCmd *command = new BackgroundCmd;
    command->mType = 2;
    SendCommand(command);
}

void BackgroundImpl::Update()
{
}

void BackgroundImpl::ExecuteRoutine(void (*routine)())
{
    BackgroundCmd *command = new BackgroundCmd;
    command->mType = 3;
    command->mRoutine = (void *)routine;
    SendCommand(command);
}

void BackgroundImpl::ExecuteArgRoutine(void (*routine)(void *), void *arg)
{
    BackgroundCmd *command = new BackgroundCmd;
    command->mType = 4;
    command->mRoutine = (void *)routine;
    command->mArg = arg;
    SendCommand(command);
}

void BackgroundImpl::SendCommand(BackgroundCmd *command)
{
    mCommands.Send((u32)command, 1);
}

// Wii: waits until the thread has run every command sent before this one, by sending one
// that releases a semaphore. From the thread itself it returns at once.
void BackgroundImpl::Flush()
{
    if (IsCallingThread())
        return;
    ESemaphore done;
    done.Create(1, 0);
    BackgroundCmd *command = new BackgroundCmd;
    command->mType = 1;
    command->mRoutine = &done;
    mCommands.Send((u32)command, 1);
    done.Acquire(0xFFFFFFFF);
    done.Destroy();
}
