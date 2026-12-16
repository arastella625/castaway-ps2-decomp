#include "base/core/EFile.h"
#include "engine/resource/EResourceLoaderImpl.h"

extern "C" int stricmp(const char *a, const char *b);

// Drops a queued load instead of loading the resource only to free it.
inline bool EResLoaderMsgPriQueue::CollapseDelRef(EResourceManager *manager, u32 id)
{
    if (!manager || !id)
        return false;
    LockQueue(&mMutex);
    for (Node *node = mHead; node; node = node->mNext) {
        EResLoadCmd *command = (EResLoadCmd *)node->mMessage;
        if (command && command->mType == EResLoadCmd::kLoad && command->mManager == manager &&
            command->mId == id) {
            command->mType = EResLoadCmd::kNone;
            UnlockQueue(&mMutex);
            return true;
        }
    }
    UnlockQueue(&mMutex);
    return false;
}

inline bool EResLoaderMsgPriQueue::IsInQueue(EResourceManager *manager, u32 id)
{
    if (!manager)
        return false;
    LockQueue(&mMutex);
    for (Node *node = mHead; node; node = node->mNext) {
        EResLoadCmd *command = (EResLoadCmd *)node->mMessage;
        if (command && command->mType == EResLoadCmd::kLoad && command->mManager == manager && command->mId == id) {
            UnlockQueue(&mMutex);
            return true;
        }
    }
    UnlockQueue(&mMutex);
    return false;
}

EResourceLoaderImpl::EResourceLoaderImpl()
{
    mPauseSemaphore.Create(1, 0);
    mRunning = false;
    for (int i = 0; i < 2; i++)
        mIndexData[i] = 0;
    mReloadsEnabled = false;
    mLoadsPaused = false;
    mBusy = false;
    _pResLoader = this;
}

EResourceLoaderImpl::~EResourceLoaderImpl()
{
    _pResLoader = 0;
    mPauseSemaphore.Destroy();
}

static inline void StartThread(EThread *thread, const char *name, int priority, int stackSize)
{
    thread->mName = name;
    thread->Create(priority, stackSize, 0);
    thread->Start();
}

void EResourceLoaderImpl::Init()
{
    mBusy = false;
    allocateGlobalIndex();
    mQueue.Create(1500);
    StartThread(this, "Resource Loader", 95, 0x8000);
    mLoadsPaused = false;
    mRunning = true;
}

void EResourceLoaderImpl::Shutdown()
{
    FlushCommandQueue();
    TerminateThread();
    mQueue.Destroy();
    for (int i = 0; i < 2; i++) {
        MainHeap()->Free(mIndexData[i]);
        mIndexData[i] = 0;
    }
    mRunning = false;
    mBusy = false;
    Destroy();
}

void EResourceLoaderImpl::TerminateThread()
{
    EResLoadCmd *command = new EResLoadCmd;
    command->mType = EResLoadCmd::kTerminate;
    sendCommand(command);
}

bool EResourceLoaderImpl::IsCallingThread()
{
    return EThread::IsCallingThread();
}

void EResourceLoaderImpl::Update()
{
}

void EResourceLoaderImpl::sendCommand(EResLoadCmd *command)
{
    mQueue.Send((u32)command, true);
}

// Waits until everything queued so far is done.
void EResourceLoaderImpl::FlushCommandQueue()
{
    if (IsCallingThread())
        return;
    ESemaphore done;
    done.Create(1, 0);
    EResLoadCmd *command = new EResLoadCmd;
    command->mType = EResLoadCmd::kSignal;
    command->mBuffer = &done;
    mQueue.Send((u32)command, true);
    done.Acquire(0xFFFFFFFF);
    done.Destroy();
}

// Returns where the manager's archive starts in a global index.
const void *EResourceLoaderImpl::AddManager(EResourceManager *manager)
{
    EMutexLock lock(&mManagerMutex);
    mManagers.AddTail(manager);
    return getIndexPointer(EString(manager->mName));
}

void EResourceLoaderImpl::RemoveManager(EResourceManager *manager)
{
    if (mRunning) {
        FlushCommandQueue();
        EMutexLock lock(&mManagerMutex);
        mManagers.Remove(manager);
    }
}

bool EResourceLoaderImpl::CollapseDelRef(EResourceManager *manager, u32 id)
{
    return mQueue.CollapseDelRef(manager, id);
}

bool EResourceLoaderImpl::IsInQueue(EResourceManager *manager, u32 id)
{
    return mQueue.IsInQueue(manager, id);
}

void EResourceLoaderImpl::Unload(EResourceManager *manager, u32 id)
{
    if (!manager || !id)
        return;
    if (IsCallingThread()) {
        manager->DelRef(id, 1);
        return;
    }
    EResLoadCmd *command = new EResLoadCmd;
    command->mType = EResLoadCmd::kUnload;
    command->mId = id;
    command->mManager = manager;
    command->mFile = 0;
    command->mOffset = 0;
    command->mSize = 0;
    command->mWait = false;
    mQueue.Send((u32)command, true);
}

u32 EResourceLoaderImpl::ReadData(EFile *file, void *buffer, u32 offset, u32 size, bool wait,
                                  EResLoadCmdResult *result)
{
    u32 count = 0;
    if (IsCallingThread()) {
        file->Seek(offset, EFile::SeekType_Unnamed);
        count = file->Read(buffer, size);
        if (result) {
            result->mSize = count;
            result->mDone = true;
            result->field_0x4 = 0;
        }
    } else {
        EResLoadCmd *command = new EResLoadCmd;
        command->mType = EResLoadCmd::kRead;
        command->mFile = file;
        command->mOffset = offset;
        command->mSize = size;
        command->mBuffer = buffer;
        command->mResult = result;
        command->mId = 0;
        command->mManager = 0;
        command->mWait = wait;
        mQueue.Send((u32)command, true);
        if (wait) {
            FlushCommandQueue();
            count = command->mSize;
            delete command;
        }
    }
    return count;
}

u32 EResourceLoaderImpl::ReadData(EResourceManager *manager, void *buffer, u32 offset, u32 size, bool wait,
                                  EResLoadCmdResult *result)
{
    u32 count = 0;
    if (IsCallingThread())
        return ReadData((EFile *)manager->GetArchiveFile(), buffer, offset, size, true, 0);
    EResLoadCmd *command = new EResLoadCmd;
    command->mType = EResLoadCmd::kRead;
    command->mId = 0;
    command->mManager = manager;
    command->mFile = 0;
    command->mOffset = offset;
    command->mSize = size;
    command->mBuffer = buffer;
    command->mResult = result;
    command->mWait = wait;
    EFile *file = (EFile *)manager->GetArchiveFile();
    if (file) {
        u32 sector = file->GetLSN();
        if (sector)
            command->mSector = sector + (offset >> 11);
    }
    mQueue.Send((u32)command, true);
    if (wait) {
        FlushCommandQueue();
        count = command->mSize;
        delete command;
    }
    return count;
}

u32 EResourceLoaderImpl::WriteData(EFile *file, void *buffer, u32 offset, u32 size, bool wait,
                                   EResLoadCmdResult *result)
{
    u32 count = 0;
    if (IsCallingThread()) {
        file->Seek(offset, EFile::SeekType_Unnamed);
        count = file->Write(buffer, size);
        if (result) {
            result->mSize = count;
            result->mDone = true;
            result->field_0x4 = 0;
        }
    } else {
        EResLoadCmd *command = new EResLoadCmd;
        command->mType = EResLoadCmd::kWrite;
        command->mFile = file;
        command->mOffset = offset;
        command->mSize = size;
        command->mBuffer = buffer;
        command->mResult = result;
        command->mId = 0;
        command->mManager = 0;
        command->mWait = wait;
        mQueue.Send((u32)command, true);
        if (wait) {
            FlushCommandQueue();
            count = command->mSize;
            delete command;
        }
    }
    return count;
}

void EResourceLoaderImpl::GetQueueStats(int &count, int &peak, int &total, int &capacity)
{
    mQueue.GetStats(count, peak, total, capacity);
}

int EResourceLoaderImpl::GetQueuedCommandCount()
{
    return mQueue.mCount;
}

bool EResourceLoaderImpl::IsBusy()
{
    return (!mLoadsPaused && mQueue.mCount) || mBusy;
}

static inline EResourceManager *NextManager(EResourceManager *manager)
{
    return TLinkedList<EResourceManager, 0xCFC, 0xD00>::Next(manager);
}

EResourceManager *EResourceLoaderImpl::FindResourceManager(const char *name)
{
    EMutexLock lock(&mManagerMutex);
    return FindResourceManagerInternal(name);
}

inline EResourceManager *EResourceLoaderImpl::FindResourceManagerInternal(const char *name)
{
    for (EResourceManager *manager = mManagers.Head(); manager; manager = NextManager(manager)) {
        if (stricmp(manager->mName, name) == 0)
            return manager;
    }
    return 0;
}

void EResourceLoaderImpl::OpenFiles()
{
    FlushCommandQueue();
    EMutexLock lock(&mManagerMutex);
    for (EResourceManager *manager = mManagers.Head(); manager; manager = NextManager(manager))
        manager->GetArchiveFile();
}

// Wii waits for the archive to be closed; so does this.
void EResourceLoaderImpl::CloseArchiveFile(EResourceManager *manager)
{
    if (manager->field_0x50)
        return;
    if (IsCallingThread()) {
        EMutexLock lock(&mManagerMutex);
        manager->CloseArchiveFile();
    } else {
        EResLoadCmd *command = new EResLoadCmd;
        command->mType = EResLoadCmd::kCloseArchive;
        command->mManager = manager;
        command->mWait = false;
        mQueue.Send((u32)command, true);
        FlushCommandQueue();
    }
}

void EResourceLoaderImpl::AddRefDelRefAllResources()
{
    EMutexLock lock(&mManagerMutex);
    for (EResourceManager *manager = mManagers.Head(); manager; manager = NextManager(manager)) {
        if (manager->mKind == 7) {
            manager->AddDelRefAll();
            manager->FreeUnreferencedResources();
        }
    }
}

bool EResourceLoaderImpl::FreeOverFlowUnreferencedResources()
{
    bool freed = false;
    for (EResourceManager *manager = mManagers.Head(); manager; manager = NextManager(manager))
        freed = manager->FreeOverFlowUnreferencedResources() || freed;
    return freed;
}

bool EResourceLoaderImpl::FreeUnreferencedResources()
{
    bool freed = false;
    for (EResourceManager *manager = mManagers.Head(); manager; manager = NextManager(manager))
        freed = manager->FreeUnreferencedResources() || freed;
    return freed;
}

bool EResourceLoaderImpl::FreeUnreferencedResources(const char *name)
{
    EMutexLock lock(&mManagerMutex);
    EResourceManager *manager = FindResourceManagerInternal(name);
    if (manager)
        return manager->FreeUnreferencedResources();
    return false;
}

int EResourceLoaderImpl::GetUnreferencedResourceCount()
{
    int count = 0;
    for (EResourceManager *manager = mManagers.Head(); manager; manager = NextManager(manager))
        count += manager->GetUnreferencedResourceCount();
    return count;
}

int EResourceLoaderImpl::GetUnreferencedResourceCount(const char *name)
{
    EMutexLock lock(&mManagerMutex);
    int count = 0;
    EResourceManager *manager = FindResourceManagerInternal(name);
    if (manager)
        count = manager->GetUnreferencedResourceCount();
    return count;
}

void EResourceLoaderImpl::EnableReloads(bool enable)
{
    mReloadsEnabled = enable;
}

void EResourceLoaderImpl::PauseLoads()
{
    mLoadsPaused = true;
}

void EResourceLoaderImpl::UnPauseLoads()
{
    mLoadsPaused = false;
    if (mPauseSemaphore.GetMaxCount() < mPauseSemaphore.GetCount())
        mPauseSemaphore.Release();
}

bool EResourceLoaderImpl::AreLoadsPaused()
{
    return mLoadsPaused;
}

const void *EResourceLoaderImpl::getIndexPointer(const EString &name)
{
    for (int i = 0; i < 2; i++) {
        if (mIndexData[i]) {
            EResGlobalIndex index;
            index.Set(mIndexData[i]);
            int count = index.GetCount();
            for (int j = 0; j < count; j += 2) {
                if (name.CompareNoCase(index.GetText(j)) == 0)
                    return index.GetText(j + 1);
            }
        }
    }
    return 0;
}

// The thread. It stops when ProcessMessage says so.
void EResourceLoaderImpl::Main()
{
    while (true) {
        u32 message;
        mBusy = false;
        bool received = mQueue.Receive(&message, true);
        if (mLoadsPaused)
            mPauseSemaphore.Acquire(0xFFFFFFFF);
        mBusy = true;
        if (received && !ProcessMessage(message))
            return;
        EThread::ValidateAllStacks();
    }
}

void EResGlobalIndex::Set(void *data)
{
    mBase = (const char *)data;
    mWords = (int *)data;
}

int EResGlobalIndex::GetOffset(int i) const
{
    return mWords[i + 1];
}
