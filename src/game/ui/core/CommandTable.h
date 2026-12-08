#ifndef GAME_UI_CORE_COMMANDTABLE_H
#define GAME_UI_CORE_COMMANDTABLE_H

#include "common/StringFunctions.h"
#include "common/types.h"

// Wii: CBFunctorBase and its subclasses, the callback objects (a callee, a pointer to member
// function and a thunk that calls one through the other). 0x10 bytes on PS2, where a pointer
// to member function is 8 bytes; Wii's is 12, so its callee is at +0xC and its thunk at +0x10.
// The Wii constructor (game/level) stores the callee after the pointer to member function and
// a plain function in the same place, and CURTarget's constructor builds one on the stack the
// same way: the member function's 8 bytes at +0, the callee at +8, the thunk at +0xC. Calling
// one is a call of the thunk with the functor, which PS2 inlines (Wii:
// __cl__22CBFunctor1wRet<PCc,Pc>CFPCc).
class CBFunctorBase {
public:
    union {
        void *mFunc;        // 0x00  a plain function, when there is no callee
        u32 mMemberFunc[2]; // 0x00
    };
    void *mCallee;          // 0x08

    // Wii: operator int, true when the functor is set. Both builds test the callee first
    // (Wii +0xC, PS2 +8); PS2 inlines it into the UI targets' destructors.
    operator int() const { return mCallee || mFunc; }
};

template <class P1, class RT>
class CBFunctor1wRet : public CBFunctorBase {
public:
    typedef RT (*Thunk)(const CBFunctorBase &functor, P1 a);
    Thunk mThunk; // 0x0c

    RT operator()(P1 a) const { return mThunk(*this, a); }
};

template <class P1, class P2>
class CBFunctor2 : public CBFunctorBase {
public:
    typedef void (*Thunk)(const CBFunctorBase &functor, P1 a, P2 b);
    Thunk mThunk; // 0x0c

    void operator()(P1 a, P2 b) const { mThunk(*this, a, b); }
};

template <class P1>
class CBFunctor1 : public CBFunctorBase {
public:
    typedef void (*Thunk)(const CBFunctorBase &functor, P1 a);
    Thunk mThunk; // 0x0c

    void operator()(P1 a) const { mThunk(*this, a); }
};

class CBFunctor0 : public CBFunctorBase {
public:
    typedef void (*Thunk)(const CBFunctorBase &functor);
    Thunk mThunk; // 0x0c

    void operator()() const { mThunk(*this); }
};

// One command of a command table: a name and its functor, in a list that moves each command
// found to the front. Names ours. On PS2 a node is 0x14 bytes with a vptr at +0x10, and a
// list keeps a third pointer at +0x8 and its vptr at +0xC: 0x27B8D8 (which the name list calls
// GetLocalizableCommandTable::ExecuteCommand) is the constructor of such a list, chaining 300
// nodes onto +0x8. The class names of the list and node are not known.
template <class T>
struct CommandNode {
    CommandNode *mPrev; // 0x00
    CommandNode *mNext; // 0x04
    const char *mName;  // 0x08
    T *mFunctor;        // 0x0c
};

// Wii: GetVariableCommandTable, the commands UIRouter::GetVariable passes a name to. Only the
// list's ends are declared. ExecuteCommand is inlined on PS2.
class GetVariableCommandTable {
public:
    typedef CBFunctor1wRet<const char *, char *> Functor;
    CommandNode<Functor> *mHead; // 0x00
    CommandNode<Functor> *mTail; // 0x04

    char *ExecuteCommand(const char *key, const char *name)
    {
        for (CommandNode<Functor> *node = mHead; node != 0; node = node->mNext) {
            if (strcmp(node->mName, key) == 0) {
                if (node != mHead) {
                    if (node == mTail)
                        mTail = node->mPrev;
                    else
                        node->mNext->mPrev = node->mPrev;
                    node->mPrev->mNext = node->mNext;
                    node->mPrev = 0;
                    node->mNext = mHead;
                    mHead->mPrev = node;
                    mHead = node;
                }
                return (*node->mFunctor)(name);
            }
        }
        strstr(key, "_exists");
        return 0;
    }

    // Removes every command bound to the functor (UIObjectBaseClean).
    void UnInstallAllCommands(Functor &functor); // 0x27B450
};

// Wii: SetVariableCommandTable, the same for UIRouter::SetVariable.
class SetVariableCommandTable {
public:
    typedef CBFunctor2<const char *, const char *> Functor;
    CommandNode<Functor> *mHead; // 0x00
    CommandNode<Functor> *mTail; // 0x04

    void ExecuteCommand(const char *key, const char *name, const char *value)
    {
        for (CommandNode<Functor> *node = mHead; node != 0; node = node->mNext) {
            if (strcmp(node->mName, key) == 0) {
                if (node != mHead) {
                    if (node == mTail)
                        mTail = node->mPrev;
                    else
                        node->mNext->mPrev = node->mPrev;
                    node->mPrev->mNext = node->mNext;
                    node->mPrev = 0;
                    node->mNext = mHead;
                    mHead->mPrev = node;
                    mHead = node;
                }
                (*node->mFunctor)(name, value);
                return;
            }
        }
    }

    // Removes every command bound to the functor (UIObjectBaseClean).
    void UnInstallAllCommands(Functor &functor); // 0x27B820
};

// Wii: GetLocalizableCommandTable, the same for GetLocalizable. Only what callers use is
// declared.
class GetLocalizableCommandTable {
public:
    typedef CBFunctor1wRet<const char *, u16 *> Functor;
    // ActionMenu::InstallGetLocalizationItems calls it through the Wii's inline
    // UIObjectBase::InstallGetLocalizableCommand. The return type is not proven.
    int InstallCommand(const char *name, Functor &functor); // 0x27BA38
    void UnInstallAllCommands(Functor &functor); // 0x27BB08
};

#endif
