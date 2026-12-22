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
        bool operator!=(const Iterator &other) const { return mNode != other.mNode; }
    };

    Node *mHead; // 0x0

    Iterator Begin() { return Iterator(mHead); }
    Iterator End() { return Iterator(0); }
    bool Empty() const { return mHead == 0; }
};

#endif
