// Wii: AptLoad.cpp, AptLoader and AptLinker: the movie files that are loaded or loading, and
// the clips that wait for them. In the game's order. The template functions and the small
// AptFile ones at the end are inline on Wii and out of line on PS2.
#define EASTRINGC_DEFER_INLINES
#define APTFILE_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "AptFile.h"
#include "AptLoader.h"
#include "Apt.h"

inline AptFile::~AptFile()
{
    gpLoader->Invalidate(this);
    if (mState >= State_3 && mState <= State_5) {
        mMovie->mAnimation.Unresolve(mData);
        gAptFuncs.mUnloadAnimation(mHandle);
    }
}

inline bool AptFile::isFileImported(AptSharedPtr<AptFile> file)
{
    for (int i = 0; i < GetMainCharacter()->mAnimation.mImportCount; i++) {
        if (EAStringC(GetMainCharacter()->mAnimation.mImports[i].mMovie) == file->mName)
            return true;
    }
    return false;
}

inline AptFile::AptFile(const EAStringC &name) : mRefCount(0), mName(name)
{
    mState = State_1;
    mData = 0;
    mMovie = 0;
    mHandle = 0;
}

inline AptCharacter *AptFile::GetMainCharacter() const
{
    return mMovie;
}

#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptLinker.h"
#include "_Apt.h"

// Wii: AptFileNameCompare; upper and lower case are the same, and so are the slashes.
bool AptFileNameCompare(const char *a, const char *b)
{
    if (a == 0 || b == 0)
        return false;
    int length = strlen(a);
    if (length != (int)strlen(b))
        return false;
    for (int i = 0; i < length; i++) {
        if (a[i] != b[i]) {
            char x = a[i];
            char y = b[i];
            if (x >= 'a' && x <= 'z')
                x -= 0x20;
            else if (x == '\\')
                x = '/';
            if (x != y) {
                int upper;
                if (y >= 'a' && y <= 'z') {
                    upper = (char)(y - 0x20);
                } else {
                    int c = y;
                    if (c == '\\')
                        c = '/';
                    upper = c;
                }
                if (x != upper)
                    return false;
            }
        }
    }
    return true;
}

AptSharedPtr<AptFile> AptLoader::findFile(const EAStringC &name)
{
    for (AptSingleList<AptFile *>::Iterator it = mFiles.Begin(); it != mFiles.End(); ++it) {
        if (AptFileNameCompare((*it)->GetName().c_str(), name.c_str()) == true)
            return AptSharedPtr<AptFile>(*it);
    }
    return AptSharedPtr<AptFile>(0);
}

AptLoader::~AptLoader()
{
    while (!mFiles.Empty()) {
        AptSingleList<AptFile *>::Iterator it = mFiles.Begin();
        CancelPreloadedAnimation((*it)->GetName());
    }
}

void AptLoader::Invalidate(AptFile *file)
{
    if (*mFiles.Begin() == file) {
        mFiles.PopFront();
        return;
    }
    for (AptSingleList<AptFile *>::Iterator it = mFiles.Begin(); it != mFiles.End(); ++it) {
        AptSingleList<AptFile *>::Iterator next = it;
        ++next;
        if (next != mFiles.End() && *next == file) {
            mFiles.EraseAfter(it);
            return;
        }
    }
}

// Wii: GlobalNotificationFunction.
void GlobalNotificationFunction(AptSharedPtr<AptFile> file); // 0x399EA8

void AptLoader::notify(AptSharedPtr<AptFile> file)
{
    GlobalNotificationFunction(file);
}

AptSharedPtr<AptFile> AptLoader::IsLoaded(const EAStringC &name)
{
    AptSharedPtr<AptFile> file = findFile(name);
    if (file && (file->GetState() == AptFile::State_4 || file->GetState() == AptFile::State_5))
        return file;
    return AptSharedPtr<AptFile>(0);
}

AptSharedPtr<AptFile> AptLoader::Load(const EAStringC &name)
{
    AptSharedPtr<AptFile> file = findFile(name);
    if (file != 0)
        return file;
    AptFile *newFile = new AptFile(name);
    AptSharedPtr<AptFile> result(newFile);
    mFiles.PushFront(newFile);
    return result;
}

int AptLoader::AllImportsAvailable(AptSharedPtr<AptFile> file)
{
    int available = 1;
    for (int i = 0; i < file->mMovie->mAnimation.mImportCount; i++) {
        if (!IsLoaded(EAStringC(file->mMovie->mAnimation.mImports[i].mMovie))) {
            available = 0;
            break;
        }
    }
    return available;
}

void AptLoader::Update()
{
    bool again;
    do {
        again = false;
        for (AptSingleList<AptFile *>::Iterator it = mFiles.Begin(); it != mFiles.End(); ++it) {
            AptSharedPtr<AptFile> file(*it);
            for (;;) {
                int state = file->GetState();
                if (state == AptFile::State_1) {
                    file->setState(AptFile::State_2);
                    gAptFuncs.mLoadAnimation(file->GetName().c_str(), file);
                } else if (state == AptFile::State_2) {
                    break;
                } else if (state == AptFile::State_3) {
                    if (!AllImportsAvailable(file))
                        break;
                    again = true;
                    file->setState(AptFile::State_4);
                    file->mMovie->mAnimation.Link(file->mMovie, file->GetUserData());
                    notify(file);
                } else if (state == AptFile::State_4 || state == AptFile::State_5) {
                    break;
                }
                it = mFiles.Begin();
            }
        }
    } while (again);
}

void AptLoader::CompleteLoad(AptSharedPtr<AptFile> file, void *data, void *header, void *handle)
{
    AptConstFile *constants = (AptConstFile *)header;
    if (data) {
        if (constants->mMovie)
            constants->mMovie = (AptCharacter *)((int)data + (int)constants->mMovie);
        constants->mMovie->mAnimation.Resolve(data, constants, handle);
        file->setDataPointers(data, constants->mMovie, handle);
        file->setState(AptFile::State_3);
        if (constants->mMovie)
            constants->mMovie = (AptCharacter *)((int)constants->mMovie - (int)data);
        gAptFuncs.mLoaded(constants);
    }
}

void AptLoader::CancelPreloadedAnimation(const EAStringC &name)
{
    AptSharedPtr<AptFile> file = findFile(name);
    if (!file)
        return;
    int state = file->GetState();
    if (state == AptFile::State_1) {
    } else if (state == AptFile::State_2) {
        if (file->GetUserData())
            gAptFuncs.mUnloadAnimation(file->GetUserData());
    } else if (state >= AptFile::State_3 && state <= AptFile::State_5) {
        for (int i = 0; i < file->mMovie->mAnimation.mImportCount; i++) {
            AptSharedPtr<AptFile> import = findFile(EAStringC(file->mMovie->mAnimation.mImports[i].mMovie));
            if (import && !gpLinker->isFileImported(import))
                CancelPreloadedAnimation(EAStringC(file->mMovie->mAnimation.mImports[i].mMovie));
        }
    }
    file.Dispose();
}

void AptLinker::Notify(AptSharedPtr<AptFile> file)
{
    for (AptStringVector<AptSharedPtr<AptFile> >::DbgIterator it = mLoadedFiles.Begin();
         it != mLoadedFiles.End(); ++it) {
        if (*it == file)
            return;
    }
    mLoadedFiles.PushBack(file);
}

// NON_MATCHING: 44 of 684 words differ, all from three registers rotated where the old movie's
// thingy is erased (s0, s1 and s2 for the list's node, the iterator's and the file). Tried: the
// file and the new clip declared first, read through the pointer's field, by reference and in a
// scope of its own; the state in a local; the calls in the other order; the thingy made by
// constructor; ten spellings of the list's Erase, which CancelLoad matches with.
#ifdef NON_MATCHING
void AptLinker::Load(const AptNativeString &movie, EAStringC target)
{
    AptValue *value = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), 0, &target, 1, 1, 0);
    if (!value || !value->isCIH(false))
        return;
    AptSharedPtr<AptFile> file(0);
    if (!movie.EqualsInline(EAStringC(""))) {
        file = gpLoader->IsLoaded(movie);
        if (file == 0)
            file = gpLoader->Load(movie);
        else
            Notify(file);
    }
    AptCIH *clip = value->c_cih(false);
    clip->ClearCIH(true);
    if (clip->getZombieState() == 1) {
        // The movie that was there is still referred to: a new clip takes its place.
        AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator it = findThingy(clip);
        AptSharedPtr<AptLinkerThingy> thingy = *it;
        AptFile *oldFile = thingy->GetFile().Get();
        if (oldFile->GetState() != AptFile::State_5) {
            mThingies.Erase(it);
            oldFile->setState(AptFile::State_5);
        }
        AptCIH *newClip = new AptCIH((AptVirtualFunctionTable_Indices)0x13, 0, clip->mParent);
        newClip->mDepth = clip->mDepth;
        newClip->mName = clip->mName;
        if (clip->mParent) {
            newClip->mPrev = clip->mPrev;
            newClip->mNext = clip->mNext;
            clip->mParent->GetNativeHashVirtual()->Set(&clip->mName, newClip);
            clip->mParent->getSpriteInstBase()->mDisplayList.removeObject(clip);
            if (newClip->mPrev)
                newClip->mPrev->mNext = newClip;
            if (newClip->mNext)
                newClip->mNext->mPrev = newClip;
            clip->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "AptLoad.cpp", 0x2d9);
            newClip->mParent->getSpriteInstBase()->mDisplayList.placeObject(
                newClip, newClip->mDepth, 0, &newClip->mName, newClip->mParent, 1, -1,
                &newClip->mColorTransform, &newClip->mMatrix, 0, 0.0f, 0);
            clip->setIsDefined(true);
            newClip->mParent->Release(__PRETTY_FUNCTION__, APT_SOURCE_DIR "AptLoad.cpp", 0x2e6);
            clip->mParent = 0;
        } else {
            newClip->mPrev = clip->mPrev;
            newClip->mNext = clip->mNext;
            AptDisplayListState::remove(clip);
            if (newClip->mPrev)
                newClip->mPrev->mNext = newClip;
            if (newClip->mNext)
                newClip->mNext->mPrev = newClip;
            newClip->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "AptLoad.cpp", 0x2f7);
        }
        clip->setGCRoot(1);
        clip = newClip;
    }
    clip->setVtblIndex((AptVirtualFunctionTable_Indices)0x13);
    clip->mCharacterInst = 0;
    clip->setIsDefined(true);
    AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator it = findThingy(clip);
    if (it == mThingies.End()) {
        if (file != 0)
            mThingies.PushFront(new AptLinkerThingy(file, clip));
    } else {
        mThingies.Erase(it);
        if (file != 0)
            mThingies.PushFront(new AptLinkerThingy(file, clip));
    }
}
#endif

// NON_MATCHING: 10 of 676 words differ (aligned): the game fills the delay slots of the last two
// tests, of the playback and of the count, from where they jump to, and we from what follows;
// the rest is the padding of two loops that moves with it. Tried: a return type with and without
// a value, returning early, the size read again, do { } while (0) around either part, five
// spellings of the string vector's constructor and Swap the other way round.
#ifdef NON_MATCHING
void AptLinker::Update()
{
    gpLoader->Update();
    if (!gSIPlayback.mRecords || gpSavedInputCheckpoints->CanLinkPendingFiles()) {
        int count = mLoadedFiles.Size();
        AptStringVector<AptSharedPtr<AptFile> >::DbgIterator it = mLoadedFiles.Begin();
        while (it != mLoadedFiles.End()) {
            bool restarted = false;
            AptSharedPtr<AptFile> file = *it;
            for (AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator node = mThingies.Begin();
                 node != mThingies.End(); node++) {
                AptSharedPtr<AptLinkerThingy> thingy = *node;
                if (thingy->GetFile() == file && !thingy->IsAttachedToMovie()) {
                    AptCharacterAnimationInst *inst = new AptCharacterAnimationInst(file);
                    AptCIH *clip = thingy->GetTarget();
                    if (AptGetSwfVersion() == 0)
                        AptSetSwfVersion(inst->getSwfVersion());
                    clip->ClearCIH(true);
                    clip->setVtblIndex((AptVirtualFunctionTable_Indices)0x12);
                    clip->mCharacterInst = inst;
                    clip->setIsDefined(true);
                    clip->getSpriteInstBase()->mCurrentFrame = -1;
                    clip->getSpriteInstBase()->mFlag24 = 1;
                    clip->tick();
                    thingy->SetAttachedToMovie(true);
                    if (gAptFuncs.mMovieAttached)
                        gAptFuncs.mMovieAttached(file->GetName().c_str(), clip->mName.c_str());
                    if (gbSavedInputsEnabled) {
                        const EAStringC &name = file->GetName();
                        int length = name.Size();
                        AptSavedInputName record;
                        record.mTick = gnCurTick;
                        record.mType = 6;
                        strcpy(record.mName, name.c_str());
                        gAptFuncs.mSaveInput((AptSavedInputRecord *)&record, length + 6);
                    }
                    // The clip's first frame may have loaded more: start again.
                    if (count != mLoadedFiles.Size()) {
                        it = mLoadedFiles.Begin();
                        count = mLoadedFiles.Size();
                        restarted = true;
                        break;
                    }
                }
            }
            if (!restarted)
                ++it;
        }
        if (gSIPlayback.mRecords)
            gpSavedInputCheckpoints->AllLinked();
        if (count > 0) {
            AptStringVector<AptSharedPtr<AptFile> > done;
            mLoadedFiles.Swap(done);
            gpPool->runActions();
        }
    }
}
#endif

void GlobalNotificationFunction(AptSharedPtr<AptFile> file)
{
    gpLinker->Notify(file);
    if (gSIPlayback.mRecords)
        gpSavedInputCheckpoints->FileLoaded(file->GetName());
}

void AptLinker::CancelLoad(AptCIH *cih)
{
    AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator it = findThingy(cih);
    if (it != mThingies.End())
        mThingies.Erase(it);
}

int AptSharedPtrIncRef(AptFile *file)
{
    return ++file->mRefCount;
}

int AptSharedPtrDecRef(AptFile *file)
{
    return --file->mRefCount;
}

void AptSharedPtrDelete(AptFile *file)
{
    delete file;
}

int AptSharedPtrIncRef(AptLinkerThingy *thingy)
{
    return ++thingy->mRefCount;
}

int AptSharedPtrDecRef(AptLinkerThingy *thingy)
{
    return --thingy->mRefCount;
}

void AptSharedPtrDelete(AptLinkerThingy *thingy)
{
    delete thingy;
}
