#ifndef GAME_SIMULATOR_CORE_LOTTOLOTTRANSITION_H
#define GAME_SIMULATOR_CORE_LOTTOLOTTRANSITION_H

#include "game/simulator/core/Lot.h"

// The inside of LotToLotTransition, used only by LotToLotTransition.cpp.

enum { kNumLots = 0x1b };

// Wii: IsAvailable, which on PS2 asks whether somebody has used the way.
inline bool LotToLotTransition::Transition::IsAvailable() const
{
    return LotManager::Instance()->HasTransitionBeenUsed(mID);
}

// Wii: LotToLotTransition::LotNode, one lot in BuildTransitionList's search.
struct LotToLotTransition::LotNode {
    enum { kNotReached = 0, kOpen = 1, kDone = 2 };

    LotNode *mNext; // 0x00
    LotNode *mPrev; // 0x04
    int mCost;      // 0x08
    s16 mEnergy;    // 0x0c  of the way that led here
    u8 mLot;        // 0x0e
    u8 mWay;        // 0x0f  the way that led here, 0 for the first lot
    u8 mFrom;       // 0x10  the lot it came from
    u8 mState;      // 0x11
    u8 mNumWays;    // 0x12
    u8 mWays[5];    // 0x13  indexes into m_Transitions
};

// Wii: eastl::intrusive_list<LotToLotTransition::LotNode>.
class LotNodeList {
public:
    typedef LotToLotTransition::LotNode Node;

    class iterator {
    public:
        Node *mNode;

        iterator(Node *node) : mNode(node) {}
        iterator(const iterator &other) : mNode(other.mNode) {}
        Node &operator*() const { return *mNode; }
        Node *operator->() const { return mNode; }
        iterator &operator++()
        {
            mNode = mNode->mNext;
            return *this;
        }
        bool operator!=(const iterator &other) const { return mNode != other.mNode; }
    };

    struct Links {
        Node *mNext;
        Node *mPrev;
    };
    Links mAnchor; // 0x0

    Node *Anchor() { return (Node *)&mAnchor; }
    LotNodeList() { mAnchor.mNext = mAnchor.mPrev = (Node *)&mAnchor; }
    iterator begin() { return iterator(mAnchor.mNext); }
    iterator end() { return iterator(Anchor()); }
    bool empty() { return mAnchor.mPrev == Anchor(); }
    void push_front(Node &node)
    {
        node.mNext = mAnchor.mNext;
        node.mPrev = Anchor();
        mAnchor.mNext = &node;
        node.mNext->mPrev = &node;
    }
    static void remove(Node &node)
    {
        Node *prev = node.mPrev;
        Node *next = node.mNext;
        prev->mNext = next;
        next->mPrev = prev;
    }
};

inline LotToLotTransition::Transition *LotToLotTransition::FindTransition(
    Transition *transitions, u8 id)
{
    int index = id - 1;
    if ((u32)index >= kNumTransitions)
        return 0;
    return &transitions[index];
}

// The nodes are in lot order, so this is a binary search.
inline LotToLotTransition::LotNode *LotToLotTransition::FindLotNode(LotNode *nodes, u8 lot)
{
    int low = 0;
    int high = kNumLots - 1;
    while (low <= high) {
        int middle = (low + high) / 2;
        if (nodes[middle].mLot < lot)
            low = middle + 1;
        else if (lot < nodes[middle].mLot)
            high = middle - 1;
        else
            return &nodes[middle];
    }
    return 0;
}

#endif
