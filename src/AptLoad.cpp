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

#ifdef NON_MATCHING
// 85 of 116 words aligned (ours has 113): the game loads the constants 1 to 4 before the inner
// loop in the order they are used, and the high half of gAptFuncs before the outer one; ours
// has 2, 4, 1, 3 and the address in between. Matches with -mvu0-use-vf0-vf31, as
// AptCharacterAnimation::Unresolve does.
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
#endif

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
