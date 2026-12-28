#ifndef GAME_UI_CORE_COMMANDTABLE_H
#define GAME_UI_CORE_COMMANDTABLE_H

#include "common/StringFunctions.h"
#include "common/types.h"

// Returns its first argument.
extern "C" void *memcpy(void *, const void *, u32);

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

    // Wii: DummyInit, the type of the null pointer a functor is cleared with.
    class DummyInit;
    CBFunctorBase() {}
    CBFunctorBase(DummyInit *)
    {
        mCallee = 0;
        mFunc = 0;
    }

    // Wii: the constructors the templates below use. A member function's bytes are copied only
    // when there is a callee.
    typedef void (*PlainFunc)();
    CBFunctorBase(const void *callee, PlainFunc func, const void *memberFunc, u32 size)
    {
        mCallee = (void *)callee;
        if (callee)
            memcpy(mMemberFunc, memberFunc, size);
        else
            mFunc = (void *)func;
    }
    void *getCallee() const { return mCallee; }
    const u32 *getMemFunc() const { return mMemberFunc; }

    // Wii: operator int, true when the functor is set. Both builds test the callee first
    // (Wii +0xC, PS2 +8); PS2 inlines it into the UI targets' destructors.
    operator int() const { return mCallee || mFunc; }
};

template <class P1, class RT>
class CBFunctor1wRet : public CBFunctorBase {
public:
    typedef RT (*Thunk)(const CBFunctorBase &functor, P1 a);
    Thunk mThunk; // 0x0c

    CBFunctor1wRet() {}
    CBFunctor1wRet(CBFunctorBase::DummyInit *init) : CBFunctorBase(init) {}
    CBFunctor1wRet(Thunk thunk, const void *callee, CBFunctorBase::PlainFunc func,
                   const void *memberFunc, u32 size)
        : CBFunctorBase(callee, func, memberFunc, size), mThunk(thunk)
    {
    }

    RT operator()(P1 a) const { return mThunk(*this, a); }
};

template <class P1, class P2>
class CBFunctor2 : public CBFunctorBase {
public:
    typedef void (*Thunk)(const CBFunctorBase &functor, P1 a, P2 b);
    Thunk mThunk; // 0x0c

    CBFunctor2() {}
    CBFunctor2(CBFunctorBase::DummyInit *init) : CBFunctorBase(init) {}
    CBFunctor2(Thunk thunk, const void *callee, CBFunctorBase::PlainFunc func, const void *memberFunc,
               u32 size)
        : CBFunctorBase(callee, func, memberFunc, size), mThunk(thunk)
    {
    }

    void operator()(P1 a, P2 b) const { mThunk(*this, a, b); }
};

template <class P1>
class CBFunctor1 : public CBFunctorBase {
public:
    typedef void (*Thunk)(const CBFunctorBase &functor, P1 a);
    Thunk mThunk; // 0x0c

    CBFunctor1() {}
    CBFunctor1(CBFunctorBase::DummyInit *init) : CBFunctorBase(init) {}
    CBFunctor1(Thunk thunk, const void *callee, CBFunctorBase::PlainFunc func, const void *memberFunc,
               u32 size)
        : CBFunctorBase(callee, func, memberFunc, size), mThunk(thunk)
    {
    }

    void operator()(P1 a) const { mThunk(*this, a); }
};

class CBFunctor0 : public CBFunctorBase {
public:
    typedef void (*Thunk)(const CBFunctorBase &functor);
    Thunk mThunk; // 0x0c

    CBFunctor0() {}
    CBFunctor0(CBFunctorBase::DummyInit *init) : CBFunctorBase(init) {}
    CBFunctor0(Thunk thunk, const void *callee, CBFunctorBase::PlainFunc func, const void *memberFunc,
               u32 size)
        : CBFunctorBase(callee, func, memberFunc, size), mThunk(thunk)
    {
    }

    void operator()() const { mThunk(*this); }
};

// Wii: CBMemberTranslator0, 1, 1wRet and 2 and makeFunctor, which bind a member function to an object. The
// thunk calls the member function through the functor's copy of the pointer.
template <class Callee, class MemFunc>
class CBMemberTranslator0 : public CBFunctor0 {
public:
    CBMemberTranslator0(Callee &callee, const MemFunc &func)
        : CBFunctor0(thunk, &callee, 0, &func, sizeof(MemFunc))
    {
    }
    static void thunk(const CBFunctorBase &functor)
    {
        Callee *callee = (Callee *)functor.getCallee();
        MemFunc &func = *(MemFunc *)functor.getMemFunc();
        (callee->*func)();
    }
};

template <class P1, class Callee, class MemFunc>
class CBMemberTranslator1 : public CBFunctor1<P1> {
public:
    CBMemberTranslator1(Callee &callee, const MemFunc &func)
        : CBFunctor1<P1>(thunk, &callee, 0, &func, sizeof(MemFunc))
    {
    }
    static void thunk(const CBFunctorBase &functor, P1 a)
    {
        Callee *callee = (Callee *)functor.getCallee();
        MemFunc &func = *(MemFunc *)functor.getMemFunc();
        (callee->*func)(a);
    }
};

template <class P1, class RT, class Callee, class MemFunc>
class CBMemberTranslator1wRet : public CBFunctor1wRet<P1, RT> {
public:
    CBMemberTranslator1wRet(Callee &callee, const MemFunc &func)
        : CBFunctor1wRet<P1, RT>(thunk, &callee, 0, &func, sizeof(MemFunc))
    {
    }
    static RT thunk(const CBFunctorBase &functor, P1 a)
    {
        Callee *callee = (Callee *)functor.getCallee();
        MemFunc &func = *(MemFunc *)functor.getMemFunc();
        return (callee->*func)(a);
    }
};

template <class P1, class P2, class Callee, class MemFunc>
class CBMemberTranslator2 : public CBFunctor2<P1, P2> {
public:
    CBMemberTranslator2(Callee &callee, const MemFunc &func)
        : CBFunctor2<P1, P2>(thunk, &callee, 0, &func, sizeof(MemFunc))
    {
    }
    static void thunk(const CBFunctorBase &functor, P1 a, P2 b)
    {
        Callee *callee = (Callee *)functor.getCallee();
        MemFunc &func = *(MemFunc *)functor.getMemFunc();
        (callee->*func)(a, b);
    }
};

template <class Callee, class RT, class CallType>
inline CBMemberTranslator0<Callee, RT (CallType::*)()>
makeFunctor(CBFunctor0 *, Callee &callee, RT (CallType::*const &func)())
{
    typedef RT (CallType::*MemFunc)();
    return CBMemberTranslator0<Callee, MemFunc>(callee, func);
}

template <class P1, class Callee, class RT, class CallType, class CallP1>
inline CBMemberTranslator1<P1, Callee, RT (CallType::*)(CallP1)>
makeFunctor(CBFunctor1<P1> *, Callee &callee, RT (CallType::*const &func)(CallP1))
{
    typedef RT (CallType::*MemFunc)(CallP1);
    return CBMemberTranslator1<P1, Callee, MemFunc>(callee, func);
}

template <class P1, class TRT, class Callee, class RT, class CallType, class CallP1>
inline CBMemberTranslator1wRet<P1, TRT, Callee, RT (CallType::*)(CallP1)>
makeFunctor(CBFunctor1wRet<P1, TRT> *, Callee &callee, RT (CallType::*const &func)(CallP1))
{
    typedef RT (CallType::*MemFunc)(CallP1);
    return CBMemberTranslator1wRet<P1, TRT, Callee, MemFunc>(callee, func);
}

template <class P1, class P2, class Callee, class RT, class CallType, class CallP1, class CallP2>
inline CBMemberTranslator2<P1, P2, Callee, RT (CallType::*)(CallP1, CallP2)>
makeFunctor(CBFunctor2<P1, P2> *, Callee &callee, RT (CallType::*const &func)(CallP1, CallP2))
{
    typedef RT (CallType::*MemFunc)(CallP1, CallP2);
    return CBMemberTranslator2<P1, P2, Callee, MemFunc>(callee, func);
}

#endif
