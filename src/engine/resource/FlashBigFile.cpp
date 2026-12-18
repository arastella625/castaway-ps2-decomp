#include "engine/resource/EResourceRefInline.h"
#include "engine/manager/EFlashManager.h"
#include "engine/resource/FlashBigFile.h"
#include "engine/resource/ERTexture.h"
#include "game/level/EResourceManager.h"
#include "common/StringFunctions.h"

// Wii: a file is a texture when its name ends in ".tgq".
bool FlashBigFile::IsTexture(int index)
{
    const char *name = BIG_locateentry(mBig, 0, &index, 0, 0);
    int length = strlen(name);
    if (length < 4)
        return false;
    return stricmp(name + (length - 4), ".tgq") == 0;
}

void *FlashBigFile::GetDataSection(const char *name)
{
    int index, size, offset;
    BIG_locateentry(mBig, name, &index, &size, &offset);
    return mEntries[index];
}

// Wii: geometry entries start with their format's name; any other entry gives 0.
void *FlashBigFile::GetGeometry(const char *name)
{
    int index, size, offset;
    BIG_locateentry(mBig, name, &index, &size, &offset);
    char *entry = (char *)mEntries[index];
    if (strcmp(entry, "Apt PCGL geometry file\x1a") == 0)
        return entry;
    return 0;
}

// Wii: the caller gets a reference, through the texture's manager when it has one.
ERTexture *FlashBigFile::GetTexture(const char *name, int &width, int &height)
{
    int index, size, offset;
    BIG_locateentry(mBig, name, &index, &size, &offset);
    FlashBigTexture *entry = (FlashBigTexture *)mEntries[index];
    ERTexture *texture = entry->mTexture;
    if (texture->mManager)
        texture->mManager->AddRef(texture);
    else
        texture->mRefCount++;
    width = entry->mWidth;
    height = entry->mHeight;
    return entry->mTexture;
}

inline FlashBigTexture::~FlashBigTexture()
{
    if (mTexture)
        mTexture->DelRef();
    mWidth = 0;
    mHeight = 0;
}

FlashBigFile::FlashBigFile() : mBig(0), mEntries(0)
{
}

FlashBigFile::~FlashBigFile()
{
    int count = BIG_count(mBig);
    for (int i = 0; i < count; i++) {
        if (IsTexture(i))
            delete (FlashBigTexture *)mEntries[i];
        else
            _flashman.Free(mEntries[i]);
        mEntries[i] = 0;
    }
    _flashman.Free(mEntries);
    mEntries = 0;
    _flashman.Free((void *)mBig);
    mBig = 0;
}
