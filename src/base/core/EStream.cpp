#include "base/core/EStream.h"
#include "base/core/ENodeListInline.h"
#include "base/core/ERedBlackTreeInline.h"
#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "game/level/EStorable.h"

// Reads `count` objects by class: a key, a version and how many of that class, then each object's
// own data, with one byte after it. The last word says which of them is the root.
EStorable *EStream::ReadStructure(u32 count)
{
    u16 version;
    u8 mark;
    u32 key;
    int number;
    u32 root;
    int total = count;
    mInStructure = true;
    mObjects = new EStorable *[total];
    int made = 0;
    while (made < total) {
        Read(&key, 4);
        ETypeInfo *type = ETypeInfo::Find(key);
        Read(&version, 2);
        type->mNoName = version;
        Read(&number, 4);
        while (number--)
            mObjects[made++] = type->mNew();
    }
    for (int i = 0; i < total; i++) {
        mObjects[i]->Read(*this);
        Read(&mark, 1);
    }
    Read(&root, 4);
    EStorable *object = mObjects[root];
    delete[] mObjects;
    mInStructure = false;
    return object;
}

#ifdef NON_MATCHING
// 2 of 131 words differ: the game sets InsertAt's last argument (-1) before the key, and ours
// after it. Tried the -1 as a literal, int, u32, long, const and static local, set early or
// late; the insert as a helper with an int, u32 or long value; and the search written out.
EStream &operator<<(EStream &stream, EStorable *object)
{
    if (object) {
        if (stream.mInStructure) {
            stream.mPointers->AddTail(stream.GetPos());
            stream << (u32)object;
            int number = -1; // none yet
            if (InsertInline(stream.mNumbers, (u32)object, number, false)) {
                if (stream.mPlace)
                    stream.mPending->InsertBefore(stream.mPlace, (u32)object);
                else
                    stream.mPending->AddTail((u32)object);
            }
        } else {
            stream.WriteStructure(*object);
        }
    } else {
        stream << (u32)0;
    }
    return stream;
}
#endif

EStream &operator>>(EStream &stream, EStorable *&object)
{
    u32 number;
    stream >> number;
    if (number) {
        if (stream.mInStructure)
            object = stream.mObjects[number - 1];
        else
            object = stream.ReadStructure(number);
    } else {
        object = 0;
    }
    return stream;
}

// Returns the length with the terminator, and reads all of it even when the buffer is full.
// BUG: the terminator of a string that didn't fit goes at 0x50 at most, whatever the buffer's size.
int EStream::ReadString(char *buffer, int size)
{
    char c;
    int length = 0;
    do {
        Read(&c, 1);
        if (length < size)
            buffer[length] = c;
        length++;
    } while (c);
    if (size < length) {
        if (size > 0x50)
            size = 0x50;
        buffer[size - 1] = 0;
    }
    return length;
}

int EStream::WriteString(const char *text)
{
    u8 c;
    int length;
    for (length = 0; text[length]; length++) {
        c = text[length];
        Write(&c, 1);
    }
    c = 0;
    Write(&c, 1);
    return length + 1;
}

EFile *EStream::GetFile()
{
    return 0;
}

static inline EStream &WriteVec3(EStream &stream, const EVec3 &vec)
{
    return stream << vec.x << vec.y << vec.z;
}

static inline EStream &ReadVec3(EStream &stream, EVec3 &vec)
{
    return stream >> vec.x >> vec.y >> vec.z;
}

EStream &operator<<(EStream &stream, const EVec3 &vec)
{
    return WriteVec3(stream, vec);
}

EStream &operator<<(EStream &stream, const EBound3 &box)
{
    return stream << box.mMin.x << box.mMin.y << box.mMin.z << box.mMax.x << box.mMax.y << box.mMax.z;
}

EStream &operator<<(EStream &stream, const EBoundSphere &sphere)
{
    return WriteVec3(stream, sphere.mCenter) << sphere.mRadius;
}

EStream &operator>>(EStream &stream, EVec3 &vec)
{
    return ReadVec3(stream, vec);
}

EStream &operator>>(EStream &stream, EBound3 &box)
{
    return ReadVec3(ReadVec3(stream, box.mMin), box.mMax);
}

EStream &operator>>(EStream &stream, EBoundSphere &sphere)
{
    return ReadVec3(stream, sphere.mCenter) >> sphere.mRadius;
}
