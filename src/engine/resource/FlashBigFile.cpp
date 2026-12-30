#include "engine/resource/EResourceRefInline.h"
#include "base/core/EFile.h"
#include "engine/manager/EFlashManager.h"
#include "engine/resource/FlashBigFile.h"
#include "engine/resource/ERTexture.h"
#include "game/level/EResourceManager.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"

int BIG_sizeofheader(const void *data); // 0x45CB30
int Sprintf(char *buffer, const char *format, ...); // 0x3D6990

inline void *ERTexture::operator new(unsigned int size)
{
    return _textureman.Alloc(size, 8);
}

// Wii: a file is a texture when its name ends in ".tgq".
inline bool FlashBigFile::IsTextureInline(int index)
{
    const char *name = BIG_locateentry(mBig, 0, &index, 0, 0);
    int length = strlen(name);
    if (length < 4)
        return false;
    return stricmp(name + (length - 4), ".tgq") == 0;
}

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
    int index, offset, size;
    BIG_locateentry(mBig, name, &index, &offset, &size);
    return mEntries[index];
}

// Wii: geometry entries start with their format's name; any other entry gives 0.
void *FlashBigFile::GetGeometry(const char *name)
{
    int index, offset, size;
    BIG_locateentry(mBig, name, &index, &offset, &size);
    char *entry = (char *)mEntries[index];
    if (strcmp(entry, "Apt PCGL geometry file\x1a") == 0)
        return entry;
    return 0;
}

// Wii: the caller gets a reference, through the texture's manager when it has one.
ERTexture *FlashBigFile::GetTexture(const char *name, int &width, int &height)
{
    int index, offset, size;
    BIG_locateentry(mBig, name, &index, &offset, &size);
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

// Reads the archive's header and then each file; a texture is turned into its resource.
void FlashBigFile::LoadFiles(EFile *file)
{
    u8 header[24];
    int start = file->Tell();
    file->Read(header, sizeof(header));
    int size = BIG_sizeofheader(header);
    mBig = _flashman.Alloc(size, 8);
    memcpy((void *)mBig, header, sizeof(header));
    file->Read((u8 *)mBig + sizeof(header), size - sizeof(header));
    int count = BIG_count(mBig);
    mEntries = (void **)_flashman.Alloc(count * sizeof(void *), 8);
    for (int i = 0; i < count; i++) {
        int offset, entrySize;
        if (BIG_locateentry(mBig, 0, &i, &offset, &entrySize) && entrySize != -1) {
            mEntries[i] = _flashman.Alloc(entrySize, 8);
            file->Seek(start + offset, (EFile::SeekType)0);
            file->Read(mEntries[i], entrySize);
            if (IsTextureInline(i))
                mEntries[i] = CreateTexture(i);
        } else {
            mEntries[i] = 0;
        }
    }
}

// Our name: the size is a parameter here, so the call to memcpy stays.
inline void CopyBytes(void *to, const void *from, unsigned int size)
{
    memcpy(to, from, size);
}

#ifdef NON_MATCHING
// 93 of 96 words match. The game adds the pixel count to the colours' address with madd, where we
// get mult and addu, as in Neighborhood::GetTotalAspirationPoints. Tried twelve spellings: one
// expression or two, a struct for the header, named factors, and sums in u32.
//
// A texture file: 4 bytes, a 32-byte picture header, the pixels (a byte each), 256 colours, then
// the size to draw it at. The colours' alpha goes from 255 to the PS2's 128.
FlashBigTexture *FlashBigFile::CreateTexture(int index)
{
    u8 *data = (u8 *)mEntries[index];
    u8 *picture = data + 4;
    u8 *colors = picture + 0x20;
    colors += *(u16 *)(picture + 0x10) * *(u16 *)(picture + 0x12);
    u8 *color = colors;
    for (int i = 0; i < 256; i++) {
        color += 3;
        *color = (u8)(int)((f32)*color * (128.0f / 255.0f));
        color++;
    }
    colors += 0x400;
    int width = 0;
    int height = 0;
    CopyBytes(&width, colors, 4);
    CopyBytes(&height, colors + 4, 4);
    ERTexture *texture = new ERTexture;
    char name[64]; // built and never used
    Sprintf(name, "%.32s%.16s", (const char *)mBig + 0x18, BIG_locateentry(mBig, 0, &index, 0, 0));
    texture->Load(data);
    FlashBigTexture *entry = new FlashBigTexture(texture, width, height);
    _flashman.Free(data);
    return entry;
}
#endif
