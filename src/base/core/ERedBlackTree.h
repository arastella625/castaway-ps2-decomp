#ifndef BASE_CORE_EREDBLACKTREE_H
#define BASE_CORE_EREDBLACKTREE_H

#include "common/types.h"

// Wii: ERedBlackTree, a map from a number to a pointer; TRedBlackTree<K, V> is its typed
// wrapper. The nodes are also a list, which is how the game walks them.
class ERedBlackTree {
public:
    struct Node {
        u8 pad_0x0[0x10];
        Node *mNext; // 0x10  Wii: Next
        u32 pad_0x14;
        u32 mKey;    // 0x18
        void *mData; // 0x1c  Wii: GetValue
    };

    Node *mHead; // 0x00  Wii: Head
    u32 pad_0x4[2];

    ERedBlackTree();      // 0x3DD5D8
    void RemoveAll();     // 0x3DD8C0
    int Remove(u32 key);  // 0x3DD818
};

#endif
