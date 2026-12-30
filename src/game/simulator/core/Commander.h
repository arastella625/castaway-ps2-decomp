#ifndef GAME_SIMULATOR_CORE_COMMANDER_H
#define GAME_SIMULATOR_CORE_COMMANDER_H

#pragma interface

#include "common/types.h"

// Unlinks item from a list chained through mNext. The game has this body inlined wherever a
// self-registering class leaves its list (~Commander, _c2DArray::RemoveArray). Written as a
// loop in the destructor it comes out rotated and longer; the `return` from an inline is what
// gives the game's single loop. Our name.
template <class T> inline void RemoveFromList(T *&head, T *item)
{
    for (T **link = &head; *link; link = &(*link)->mNext) {
        if (*link == item) {
            *link = item->mNext;
            return;
        }
    }
}

// Wii: Commander, anything that takes global commands. Each one links itself into sList when
// built and out again when destroyed; GlobalDispatch offers a command to all of them. Its
// vtable (0x4BC820) has the destructor and DoCommand. With no base class, the vptr comes
// after the fields.
class Commander {
public:
    Commander *mNext; // 0x00  the next in sList
    int field_0x4;    // 0x04
    int mID;          // 0x08  sId when it was built
    // vptr 0x0c

    static Commander *sList; // 0x4924A8  the newest first
    static int sId;          // 0x4924AC  the next ID

    Commander();
    virtual ~Commander();
    // Nonzero when the command was handled.
    virtual int DoCommand(s16 command, int arg);
};

// The constructor and destructor are out of line once (Commander.cpp, 0x248888 and 0x2488C8).
// The game's core files inline them in the derived classes (House, ObjectModule), and its core2
// files call them (cSimulator). A core file defines COMMANDER_INLINE as inline before any
// include, Commander.cpp defines it empty, and everyone else sees the declarations only.
#ifdef COMMANDER_INLINE
COMMANDER_INLINE Commander::Commander()
{
    field_0x4 = 0;
    mNext = sList;
    mID = sId++;
    sList = this;
}

COMMANDER_INLINE Commander::~Commander()
{
    RemoveFromList(sList, this);
}
#endif

// Wii: GlobalDispatch(short, int). Nonzero when any commander handled the command; every
// commander is asked, even after one has.
int GlobalDispatch(s16 command, int arg);

// The same, as cXObject::TryUpdate inlines it.
inline int GlobalDispatchInline(s16 command, int arg)
{
    int handled = 0;
    Commander *commander = Commander::sList;
    while (commander) {
        Commander *next = commander->mNext;
        if (commander->DoCommand(command, arg))
            handled = 1;
        commander = next;
    }
    return handled;
}

#endif
