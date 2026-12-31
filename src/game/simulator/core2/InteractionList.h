#ifndef GAME_SIMULATOR_CORE2_INTERACTIONLIST_H
#define GAME_SIMULATOR_CORE2_INTERACTIONLIST_H

#include "common/types.h"
#include "game/simulator/core/Interaction.h"

class cXPerson;
class cXObject;

// Wii: InteractionList, a singly linked list of interactions it owns. The link is the word at
// 0x04 of each Interaction (field_0x4 in Interaction.h); push_back copies or builds the
// interaction on the heap and adds it at the tail.
class InteractionList {
public:
    Interaction *mHead; // 0x00
    Interaction *mTail; // 0x04

    InteractionList();  // 0x1DA8F0
    ~InteractionList(); // 0x1DA900
    int size() const;   // 0x1DA948
    void push_back(const Interaction &action);                                  // 0x1DA978
    void push_back(cXPerson *person, cXObject *object, int index, int priority); // 0x1DA9D8
    void push_back(cXPerson *person, cXPerson *other);                          // 0x1DAA68
    void clear();       // 0x1DAAD8

    // Wii's name.
    struct iterator {
        Interaction *mAction; // 0x00
        iterator(Interaction *action) : mAction(action) {}
        operator Interaction *() const { return mAction; }
        iterator(const iterator &other) : mAction(other.mAction) {}
        Interaction *operator++(); // 0x1DAB50, returns the one it leaves
        // Its body, for cXPerson::ScoreInteractions, which has it inlined.
        Interaction *Advance()
        {
            Interaction *action = mAction;
            if (action)
                mAction = (Interaction *)action->field_0x4;
            return action;
        }
    };
    // Wii's names, inlined on PS2 (FlashPiMenu).
    iterator begin() const { return iterator(mHead); }
    iterator end() const { return iterator(0); }
    void remove(const iterator &position); // 0x19FFB0

    static Interaction *Next(const Interaction *action) { return (Interaction *)action->field_0x4; }
    // Wii: push_back(Interaction *), inlined into the three push_backs.
    void push_back(Interaction *action)
    {
        action->field_0x4 = 0;
        if (mTail) {
            mTail->field_0x4 = (u32)action;
            mTail = action;
        } else {
            mHead = action;
            mTail = action;
        }
    }
};

// The game has these as functions (InteractionList.cpp) and inlines them in cXPerson's autonomy
// code. A file that needs them inline asks for it.
#ifdef INTERACTIONLIST_INLINE
inline InteractionList::InteractionList()
{
    mHead = 0;
    mTail = 0;
}
inline InteractionList::~InteractionList() { clear(); }
inline int InteractionList::size() const
{
    int count = 0;
    for (Interaction *action = mHead; action; action = Next(action))
        count++;
    return count;
}
#endif

#endif
