#ifndef BASE_CORE_TLINKEDLIST_H
#define BASE_CORE_TLINKEDLIST_H

// Wii: TLinkedList<T, prevOffset, nextOffset>, a list threaded through its nodes. The numbers are
// where a node keeps its two links: ENodeList's is TLinkedList<ENodeListNode, 4, 8>, the trees'
// is TLinkedList<ERedBlackTreeNode, 12, 16>. PS2 inlines every member; only Init, RemoveAll, Head,
// Tail, Last, Next and IsEmpty have Wii names (Last and Next return the address of the link).
template <class T, int prevOffset, int nextOffset>
class TLinkedList {
public:
    T *mHead; // 0x0
    T *mTail; // 0x4

    TLinkedList() { Init(); }
    void Init() { RemoveAll(); }
    void RemoveAll()
    {
        mTail = 0;
        mHead = 0;
    }
    T *Head() const { return mHead; }
    T *Tail() const { return mTail; }
    bool IsEmpty() const { return mHead == 0; }
    static T *&Last(T *node) { return *(T **)((char *)node + prevOffset); }
    static T *&Next(void *node) { return *(T **)((char *)node + nextOffset); }

    void AddHead(T *node)
    {
        Next(node) = mHead;
        if (mHead)
            Last(mHead) = node;
        else
            mTail = node;
        Last(node) = 0;
        mHead = node;
    }
    void AddTail(T *node)
    {
        Last(node) = mTail;
        if (mTail)
            Next(mTail) = node;
        else
            mHead = node;
        Next(node) = 0;
        mTail = node;
    }
    void InsertAfter(T *place, T *node)
    {
        if (Next(place)) {
            Last(Next(place)) = node;
            Next(node) = Next(place);
            Next(place) = node;
            Last(node) = place;
        } else {
            AddTail(node);
        }
    }
    void InsertBefore(T *place, T *node)
    {
        if (Last(place)) {
            Next(Last(place)) = node;
            Last(node) = Last(place);
            Last(place) = node;
            Next(node) = place;
        } else {
            AddHead(node);
        }
    }
    void Remove(T *node)
    {
        if (mHead == node)
            mHead = Next(node);
        else
            Next(Last(node)) = Next(node);
        if (mTail == node)
            mTail = Last(node);
        else
            Last(Next(node)) = Last(node);
    }
    void DeleteAll()
    {
        T *node = mTail;
        while (node) {
            T *last = Last(node);
            delete node;
            node = last;
        }
        RemoveAll();
    }
    int GetSize() const
    {
        int count = 0;
        for (T *node = mHead; node; node = Next(node))
            count++;
        return count;
    }
};

#endif
