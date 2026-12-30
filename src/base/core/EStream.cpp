#include "base/core/EStream.h"
#include "base/core/EMemoryStream.h"
#include "base/core/ENodeListInline.h"
#include "base/core/ERedBlackTreeInline.h"
#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "game/level/EStorable.h"

#ifdef NON_MATCHING
// 2 of 584 words differ, two stores in the other order: the game zeroes `count` just before it
// sets the memory stream's vptr, and ours is just after. Tried: `count` declared or set at every
// place from the function's top to the loop, unsigned, beside a second variable; the lists and
// the stream set up in three orders.
//
// What WriteStructure has in its own body: the out-of-line copies are in EMemoryStream.cpp and
// ERedBlackTree.cpp.
inline EMemoryWriteStream::~EMemoryWriteStream()
{
    mBlocks.FreeAll();
}

inline ERedBlackTree::ERedBlackTree()
{
    mRoot = &m_sentinel;
}

static inline EStream &operator<<(EStream &stream, u8 value)
{
    stream.Write(&value, 1);
    return stream;
}

// ERedBlackTree's operator[] and Find. Our names.
static inline u32 &TreeValue(ERedBlackTree *tree, u32 key)
{
    ERedBlackTreeNode *node = tree->FindKeyOrParent(key);
    if (node && node->mKey == key)
        return node->mValue;
    return tree->InsertAt(node, key, 0)->mValue;
}

static inline ERedBlackTreeNode *FindInline(const ERedBlackTree *tree, u32 key, u32 *value)
{
    ERedBlackTreeNode *node = tree->mRoot;
    while (node != &ERedBlackTree::m_sentinel) {
        if (key == node->mKey) {
            if (value)
                *value = node->mValue;
            return node;
        }
        node = key < node->mKey ? node->mLeft : node->mRight;
    }
    return 0;
}

// Writes the root and every object it leads to into memory first, noting where each one's pointers
// are. Then out go the count, the classes with their objects' numbers (those with objects before
// their bases without), the objects in that order, each with a mark after it, and the root's number.
int EStream::WriteStructure(EStorable &root)
{
    mInStructure = true;
    int start = GetPos();
    ENodeList pending;
    mPending = &pending;
    ERedBlackTree numbers;
    mNumbers = &numbers;
    pending.AddTail((u32)&root);
    int none = -1;
    TreeValue(&numbers, (u32)&root) = none;
    ERedBlackTree types; // class to the list of its objects' numbers
    ENodeList pointers;
    mPointers = &pointers;
    EMemoryWriteStream memory;
    memory.mInStructure = true;
    memory.mPointers = mPointers;
    memory.mPending = mPending;
    memory.mNumbers = mNumbers;
    TArray<int, TArrayDefaultAllocator> starts;
    TArray<int, TArrayDefaultAllocator> lengths;
    int count = 0;
    while (pending.Head()) {
        ENodeListNode *first = pending.mList.mHead;
        EStorable *object = (EStorable *)first->mData;
        pending.mList.Remove(first);
        delete first;
        memory.mPlace = pending.Head();
        ETypeInfo *type = (ETypeInfo *)object->GetTypeInfo();
        ENodeList *list;
        bool isNew;
        if (!FindInline(&types, (u32)type, (u32 *)&list)) {
            isNew = true;
            list = new ENodeList;
            TreeValue(&types, (u32)type) = (u32)list;
        } else {
            isNew = false;
        }
        list->AddTail(count);
        TreeValue(&numbers, (u32)object) = count++;
        int position = memory.mPos;
        object->Write(memory);
        starts.Add(position);
        lengths.Add(memory.mPos - position);
        if (isNew) {
            for (type = type->mBase; type; type = type->mBase) {
                if (FindInline(&types, (u32)type, 0))
                    break;
                list = new ENodeList;
                TreeValue(&types, (u32)type) = (u32)list;
            }
        }
    }
    *this << count;
    int *order = new int[count];    // number to place in the file
    int *sequence = new int[count]; // and the other way round
    int i = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (ERedBlackTreeNode *node = types.Head(); node; node = ERedBlackTree::Next(node)) {
            ENodeList *list = (ENodeList *)node->mValue;
            if (pass != (list->Head() ? 0 : 1)) {
                int objects = 0;
                for (NLIteratorPtrType *place = list->Head(); place; place = place->mNext) {
                    sequence[i++] = place->mValue;
                    objects++;
                }
                ETypeInfo *type = (ETypeInfo *)node->mKey;
                *this << type->mKey;
                *this << type->mVersion;
                *this << objects;
            }
            if (pass)
                delete list;
        }
    }
    for (i = 0; i < count; i++)
        order[sequence[i]] = i;
    for (NLIteratorPtrType *place = pointers.Head(); place; place = place->mNext) {
        int position = place->mValue;
        u32 address = 0;
        for (int j = 0; j < 4; j++)
            ((u8 *)&address)[j] = memory.GetByte(position + j);
        int number = order[TreeValue(&numbers, address)] + 1;
        for (int j = 0; j < 4; j++)
            memory.mBlocks[(position + j) / EMemoryWriteStream::kBlockSize][(position + j) & (EMemoryWriteStream::kBlockSize - 1)] = ((u8 *)&number)[j];
    }
    for (i = 0; i < count; i++) {
        int number = sequence[i];
        int left = lengths[number];
        int position = starts[number];
        while (left) {
            u8 *block = memory.mBlocks[position / EMemoryWriteStream::kBlockSize];
            int offset = position & (EMemoryWriteStream::kBlockSize - 1);
            int size = EMemoryWriteStream::kBlockSize - offset;
            if (left < size)
                size = left;
            Write(block + offset, size);
            left -= size;
            position += size;
        }
        *this << (u8)0xB7;
    }
    *this << order[0];
    delete[] order;
    delete[] sequence;
    memory.mInStructure = false;
    mInStructure = false;
    return GetPos() - start;
}
#endif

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
