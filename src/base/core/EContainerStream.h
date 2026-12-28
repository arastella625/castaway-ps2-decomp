#ifndef BASE_CORE_ECONTAINERSTREAM_H
#define BASE_CORE_ECONTAINERSTREAM_H

#include "base/core/EFile.h"
#include "base/core/EHashTable.h"
#include "base/core/ENodeList.h"
#include "base/core/EStream.h"
#include "base/core/TArray.h"
#include "game/level/EStorable.h"

// Wii: THashTable<K, V> and TNodeList<T>, typed faces of EHashTable and ENodeList, whose entries
// are words.
template <class K, class V>
class THashTable : public EHashTable {
public:
    THashTable(int tableSize) : EHashTable(tableSize) {}
    ~THashTable() {}
    void Insert(K key, V value, bool allowDuplicate) { EHashTable::Insert((u32)key, (u32)value, allowDuplicate); }

    // Our name, for what EFontSize::Deallocate inlines: every object, then the entries.
    void SafeDeleteAll()
    {
        EHashTableNode *node = mList.Head();
        while (node) {
            V object = (V)node->mValue;
            node = node->mNext;
            object->SafeDelete();
        }
        RemoveAll();
    }
};

template <class T>
class TNodeList : public ENodeList {
public:
    TNodeList() {}
    TNodeList(bool a) : ENodeList(a) {}
    ~TNodeList() {}
    NLIteratorPtrType *AddHead(T data) { return ENodeList::AddHead((u32)data); }
    NLIteratorPtrType *AddTail(T data) { return ENodeList::AddTail((u32)data); }
    NLIteratorPtrType *Search(T data) const { return ENodeList::Search((u32)data); }
    static T GetValue(NLIteratorPtrType *node) { return (T)node->mValue; }
    // Wii's names; inlined on PS2 (EMidLotInstance). They delete the objects only when the list's
    // flag is set.
    void Delete(NLIteratorPtrType *position)
    {
        T object = (T)position->mValue;
        if (field_0x8)
            delete object;
        Remove(position);
    }
    void DeleteAll()
    {
        ENodeListNode *node = mList.Tail();
        while (node) {
            ENodeListNode *last = node->mLast;
            T object = (T)node->mData;
            if (field_0x8)
                delete object;
            node = last;
        }
        RemoveAll();
    }

    // Our name, for what EFontData::Deallocate inlines. It starts from the list's end, and only
    // deletes the objects when the list's flag is set.
    void SafeDeleteAll()
    {
        ENodeListNode *node = mList.Tail();
        while (node) {
            ENodeListNode *last = node->mLast;
            T object = (T)node->mData;
            if (field_0x8)
                object->SafeDelete();
            node = last;
        }
        RemoveAll();
    }
};

// Wii's operators for whole containers: a count, then each entry; a hash table writes its table
// size first. Those for pointers read and write objects. Each copy in the game is a
// specialization in the file that uses it (engine/graphics/EFontData.cpp).
template <class K, class V>
EStream &operator<<(EStream &stream, const THashTable<K, V> &table);
template <class K, class V>
EStream &operator>>(EStream &stream, THashTable<K, V> &table);
template <class K, class V>
EFile &operator>>(EFile &file, THashTable<K, V> &table);
template <class T>
EStream &operator<<(EStream &stream, const TNodeList<T> &list);
template <class T>
EStream &operator>>(EStream &stream, TNodeList<T> &list);
template <class T, class Allocator>
EStream &operator<<(EStream &stream, const TArray<T, Allocator> &array);
template <class T, class Allocator>
EStream &operator>>(EStream &stream, TArray<T, Allocator> &array);

// The ones PS2 inlines.
template <class T>
inline EFile &operator>>(EFile &file, TNodeList<T> &list)
{
    list.RemoveAll();
    int count;
    file >> (u32 &)count;
    while (count--) {
        EStorable *object;
        file >> object;
        list.AddTail((T)object);
    }
    return file;
}
template <class T, class Allocator>
inline EFile &operator>>(EFile &file, TArray<T, Allocator> &array)
{
    int count;
    file.Read(&count, 4);
    array.SetSize(count, 0);
    for (int i = 0; i < count; i++) {
        T &item = array[i];
        file >> item;
    }
    return file;
}

// An array of pointers: each object is read through its type.
template <class T, class Allocator>
inline EFile &operator>>(EFile &file, TArray<T *, Allocator> &array)
{
    int count;
    file.Read(&count, 4);
    array.SetSize(count, 0);
    for (int i = 0; i < count; i++) {
        T *&item = array[i];
        EStorable *object;
        file >> object;
        item = (T *)object;
    }
    return file;
}

#endif
