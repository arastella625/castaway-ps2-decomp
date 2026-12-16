#include "base/core/EFile.h"
#include "common/StringFunctions.h"
#include "game/level/EStorable.h"

EFile::EFile()
{
    mInStructure = false;
    mObjects = 0;
    mDevice = DeviceType_Any;
    mIOMode = IOMode_Any;
    mAccess = AccessMode_Any;
    field_0x14 = 0;
    mPath = 0;
    mName = 0;
    mDrive[0] = 0;
    mExtension[0] = 0;
}

EFile::~EFile()
{
    MainHeap()->Free(mPath);
    MainHeap()->Free(mName);
    mPath = 0;
    mName = 0;
}

void SplitPath(const char *path, char *drive, char *directory, char *name, char *extension)
{
    const char *dot = 0;
    u32 length;
    if (strlen(path) >= 1 && path[1] == ':') {
        if (drive) {
            strncpy(drive, path, 2);
            drive[2] = 0;
        }
        path += 2;
    } else if (drive) {
        drive[0] = 0;
    }
    const char *afterSlash = 0;
    const char *p = path;
    for (; *p; p++) {
        if (*p == '/' || *p == '\\')
            afterSlash = p + 1;
        else if (*p == '.')
            dot = p;
    }
    if (afterSlash) {
        if (directory) {
            length = afterSlash - path;
            if (length > 0xFF)
                length = 0xFF;
            strncpy(directory, path, length);
            directory[length] = 0;
        }
        path = afterSlash;
    } else if (directory) {
        directory[0] = 0;
    }
    if (dot && dot >= path) {
        if (name) {
            length = dot - path;
            if (length > 0xFF)
                length = 0xFF;
            strncpy(name, path, length);
            name[length] = 0;
        }
        if (extension) {
            length = p - dot;
            if (length > 0xFF)
                length = 0xFF;
            strncpy(extension, dot, length);
            extension[length] = 0;
        }
    } else {
        if (name) {
            length = p - path;
            if (length > 0xFF)
                length = 0xFF;
            strncpy(name, path, length);
            name[length] = 0;
        }
        if (extension)
            extension[0] = 0;
    }
}

static inline char *CopyString(const char *text)
{
    char *copy = (char *)MainHeap()->MallocWrapper(strlen(text) + 1, 0);
    if (copy) {
        strcpy(copy, text);
        return copy;
    }
    return 0;
}

void EFile::SetName(const char *path)
{
    char drive[16];
    char directory[0x100];
    char name[0x100];
    char extension[0x100];
    SplitPath(path, drive, directory, name, extension);
    if (strlen(extension) && extension[0] == '.')
        strcpy(extension, extension + 1);
    strncpy(mDrive, drive, sizeof(mDrive));
    mDrive[3] = 0;
    strncpy(mExtension, extension, sizeof(mExtension));
    mExtension[3] = 0;
    MainHeap()->Free(mPath);
    MainHeap()->Free(mName);
    mPath = CopyString(directory);
    mName = CopyString(name);
}

// EStream::ReadStructure for a file: the objects load themselves instead of reading.
EStorable *EFile::ReadStructure(u32 count)
{
    u16 version;
    u8 mark;
    u32 key;
    int number;
    u32 root;
    mInStructure = true;
    mObjects = new EStorable *[count];
    u32 made = 0;
    while (made < count) {
        Read(&key, 4);
        ETypeInfo *type = ETypeInfo::Find(key);
        Read(&version, 2);
        type->mNoName = version;
        Read(&number, 4);
        while (number--)
            mObjects[made++] = type->mNew();
    }
    for (u32 i = 0; i < count; i++) {
        mObjects[i]->Load(*this);
        Read(&mark, 1);
    }
    Read(&root, 4);
    EStorable *object = mObjects[root];
    delete[] mObjects;
    mInStructure = false;
    return object;
}

// Reads a version for the object's class and each class it derives from, then loads it.
EFile &operator>>(EFile &file, EStorable &object)
{
    const ETypeInfo *type = object.GetTypeInfo();
    do {
        u16 version;
        file.Read(&version, 2);
        ((ETypeInfo *)type)->mNoName = version;
        type = type->mBase;
    } while (type);
    object.Load(file);
    return file;
}

EFile &operator>>(EFile &file, EStorable *&object)
{
    u32 number;
    file.Read(&number, 4);
    if (number) {
        if (file.mInStructure)
            object = file.mObjects[number - 1];
        else
            object = file.ReadStructure(number);
    } else {
        object = 0;
    }
    return file;
}
