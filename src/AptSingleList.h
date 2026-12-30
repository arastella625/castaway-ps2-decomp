#ifndef APTSINGLELIST_H
#define APTSINGLELIST_H

#include "AptValueGCAllocator.h"

// Wii: CommonSense::SingleList::SingleList<T, AptSingleListPolicy>, a list linked one way whose
// nodes come from the non-GC pool. Functions of their own on Wii, inlined on PS2.
template <class T> class AptSingleList {
public:
    struct Node {
        T mValue;    // 0x0
        Node *mNext; // 0x4

        Node(const T &value, Node *next) : mValue(value), mNext(next) {}
        static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
        static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }
    };

    class Iterator {
    public:
        Node *mNode; // 0x0

        Iterator(Node *node) : mNode(node) {}
        Iterator(const Iterator &other) : mNode(other.mNode) {}
        T &operator*() const { return mNode->mValue; }
        Iterator &operator++()
        {
            mNode = mNode->mNext;
            return *this;
        }
        Iterator operator++(int)
        {
            Iterator before(*this);
            ++*this;
            return before;
        }
        bool operator==(const Iterator &other) const { return mNode == other.mNode; }
        bool operator!=(const Iterator &other) const { return mNode != other.mNode; }
    };

    Node *mHead; // 0x0

    AptSingleList() : mHead(0) {}
    ~AptSingleList()
    {
        while (!Empty())
            PopFront();
    }

    Iterator Begin() { return Iterator(mHead); }
    Iterator End() { return Iterator(0); }
    bool Empty() const { return mHead == 0; }
    void PushFront(const T &value)
    {
        Node *node = new Node(value, 0);
        node->mNext = mHead;
        mHead = node;
    }
    void PopFront()
    {
        if (mHead) {
            Node *next = mHead->mNext;
            delete mHead;
            mHead = next;
        }
    }
    static void EraseAfter(Node *before)
    {
        Node *node = before->mNext;
        if (node)
            before->mNext = node->mNext;
        delete node;
    }
    void EraseAfter(Iterator &it) { EraseAfter(it.mNode); }
    void Erase(Iterator &it)
    {
        if (it.mNode == mHead) {
            PopFront();
        } else {
            Node *before = mHead;
            while (before && before->mNext != it.mNode)
                before = before->mNext;
            // EraseAfter's body, but reading the next node each time (AptLinker::CancelLoad).
            Node *node = before->mNext;
            if (before->mNext)
                before->mNext = before->mNext->mNext;
            delete node;
        }
    }
};

#endif
