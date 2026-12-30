#include "base/core/EFile.h"
#include "common/ERQuickdata.h"

// A relocatable image: a header of its own, then one of these for each part that is loaded only
// when asked for (a language), then the data. Wii: EXPORT_DIRECTORY; the field names are ours.
struct EXPORT_DIRECTORY {
    u32 mHeaderSize;  // 0x00  0x18, its own size
    u32 mDataStart;   // 0x04  from the start of the image, as every offset here
    u32 mDataSize;    // 0x08
    u32 mFixups;      // 0x0C
    u32 mFixupsSize;  // 0x10
    u32 mBase;        // 0x14  the address the pointers in the data are for
};

// Reads words from the file sixteen at a time. Name ours.
struct FixupReader {
    u32 mWords[16];
    u32 mNext;      // 0x40
    u32 mCount;     // 0x44
    u32 mRemaining; // 0x48  not yet read from the file
    EFile *mFile;   // 0x4C
    bool mAtEnd;    // 0x50

    FixupReader() { memset(this, 0, sizeof(*this)); }
    void Start(EFile *file, u32 count)
    {
        mFile = file;
        mRemaining = count;
    }
    u32 Read()
    {
        u32 value = 0;
        if (mNext >= mCount) {
            u32 count = mRemaining <= 16 ? mRemaining : 16;
            if (count) {
                count = mFile->Read(mWords, count * 4) / 4;
                mNext = 0;
                mCount = count;
                mRemaining -= count;
            }
        }
        if (mNext < mCount)
            value = mWords[mNext++];
        else
            mAtEnd = true;
        return value;
    }
};

// Wii's name. Adds `delta` to each pointer in the image. A fixup is an offset with the kind in its
// low two bits: one pointer, a run of them (the count, then the offset), two, or three.
bool applyFixups(void *image, unsigned int delta, EFile *file, unsigned int start,
                        const EXPORT_DIRECTORY &directory)
{
    bool applied = false;
    FixupReader reader;
    u32 position = start + directory.mFixups;
    if (position == (u32)file->Seek(position, EFile::SeekType_Unnamed)) {
        reader.Start(file, directory.mFixupsSize / 4);
        u32 fixup = reader.Read();
        while (!reader.mAtEnd) {
            u32 *pointer = (u32 *)((u8 *)image + fixup);
            switch (fixup & 3) {
            case 0:
                pointer[0] += delta;
                break;
            case 1: {
                u32 count = fixup >> 2;
                pointer = (u32 *)((u8 *)image + reader.Read());
                while (count-- > 0)
                    pointer[count] += delta;
                break;
            }
            case 2:
                pointer = (u32 *)((u32)pointer & 0xFFFFFFFC);
                pointer[1] += delta;
                pointer[0] += delta;
                break;
            case 3:
                pointer = (u32 *)((u32)pointer & 0xFFFFFFFC);
                pointer[2] += delta;
                pointer[1] += delta;
                pointer[0] += delta;
                break;
            }
            fixup = reader.Read();
        }
        applied = true;
    }
    return applied;
}

static inline bool SeekTo(EFile *file, u32 position)
{
    return position == (u32)file->Seek(position, EFile::SeekType_Unnamed);
}

// Wii's name. Reads an image into `block`, or a new block when that is 0, and the part asked for
// into its end, which has room for the largest. 0 when anything goes wrong.
void *ReloadXImage(EFile *file, void *block, u32 &size, int part)
{
    u8 *image = 0;
    u32 largest = 0;
    u32 start = file->Tell();
    EXPORT_DIRECTORY directory;
    if (file->Read(&directory, sizeof(directory)) == sizeof(directory) &&
        directory.mHeaderSize == sizeof(directory)) {
        EXPORT_DIRECTORY chosen;
        EXPORT_DIRECTORY entry;
        chosen.mDataStart = 0;
        chosen.mDataSize = 0;
        int count = (directory.mDataStart - sizeof(directory)) / directory.mHeaderSize;
        if (part >= count)
            part = count ? 0 : -1;
        u32 total = directory.mDataSize;
        if (part >= 0) {
            int i = 0;
            do {
                if (file->Read(&entry, sizeof(entry)) != sizeof(entry) || entry.mHeaderSize != sizeof(entry))
                    goto done;
                if (entry.mDataSize >= largest)
                    largest = entry.mDataSize;
                if (i == part)
                    chosen = entry;
                i++;
            } while (i < count);
            total = ((total + 3) & 0xFFFFFFFC) + largest;
        } else {
            chosen.mDataStart = 0;
            chosen.mDataSize = 0;
        }
        if (SeekTo(file, start + directory.mDataStart)) {
            if (block && size) {
                if (total != size)
                    goto done;
                image = (u8 *)block;
            } else {
                image = (u8 *)_quickdataman.Alloc(total, 8);
            }
            if (image) {
                size = total;
                u32 delta;
                if (directory.mDataSize != file->Read(image, directory.mDataSize)) {
                    _quickdataman.Free(image);
                    image = 0;
                    goto done;
                }
                delta = (u32)image - directory.mBase;
                if (delta && !applyFixups(image, delta, file, start, directory)) {
                    _quickdataman.Free(image);
                    image = 0;
                    goto done;
                }
                if (part >= 0) {
                    if (!SeekTo(file, start + chosen.mDataStart)) {
                        _quickdataman.Free(image);
                        image = 0;
                        goto done;
                    }
                    u8 *end = image + (total - largest);
                    if (chosen.mDataSize != file->Read(end, chosen.mDataSize)) {
                        _quickdataman.Free(image);
                        image = 0;
                        goto done;
                    }
                    delta = (u32)image - directory.mBase;
                    if (delta && !applyFixups(end, delta, file, start, chosen)) {
                        _quickdataman.Free(image);
                        image = 0;
                    }
                }
            }
        }
    }
done:
    return image;
}
