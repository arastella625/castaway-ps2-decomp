#ifndef BASE_NGC_ETHREAD_H
#define BASE_NGC_ETHREAD_H

#pragma interface

#include "common/types.h"

// Wii: EThread, a kernel thread with its own stack, kept in the list _threadList. The Wii
// object embeds an OSThread (0x320 bytes); the PS2 one keeps only the kernel's thread id.
// Each field's Wii offset is given beside it, from the Wii constructor, Destroy and
// DeallocateStack, whose PS2 bodies do the same things at these offsets. PS2 keeps the
// vptr after the fields, at 0x20 (the constructor stores 0x4FEE70 there).
class EThread {
public:
    EThread *mPrev;    // 0x00  Wii 4
    EThread *mNext;    // 0x04  Wii 8
    int mThreadId;     // 0x08  Wii 0x328; -1 when no thread exists
    void *mStack;      // 0x0C  Wii 0x32C
    int mStackSize;    // 0x10  Wii 0x330
    bool mOwnsStack;   // 0x14  Wii 0x334: the stack came from MainHeap and is freed with it
    // Set once SetupStack has filled the stack with 0xDB (Wii 0x335), so it can be
    // checked for use later; cleared with the stack.
    bool mStackPainted; // 0x18
    const char *mName; // 0x1C  Wii 0x338; "" from the constructor
    // vptr               0x20

    EThread();                       // 0x3E2100
    virtual ~EThread();              // 0x3E2148
    virtual void Main();             // 0x3E0EA8
    void Destroy();                  // 0x3E0CD0
    void DeallocateStack();          // 0x3E21B0
    // DeallocateStack's body, which Destroy inlines on PS2 (defined in EThread.cpp, so this
    // header needs no EAHeap).
    void DeallocateStackInline();
    bool IsCallingThread();          // 0x3E24E0
    bool SetupStack(int size, void *stack);          // 0x3DF238
    bool Create(int priority, int size, void *stack); // 0x3E2200
    static void ThreadEntryPoint(void *thread);      // 0x3E22E8
    // Wii: resumes the kernel thread. The PS2 body (0x3E23D0) first switches on the
    // thread's status; the return type is unproven.
    void Start();
    static int GetCurrentThreadId(); // 0x3E2580
    // Wii: checks the painted stack; empty on PS2. BackgroundImpl::Main calls it per command.
    void ValidateStack(); // 0x3DF2E8
    static void ValidateAllStacks(); // 0x3DF2F0, empty
    static void PrintAllThreads();   // 0x3DF2F8, walks the list and prints nothing
    void AttachToCallingThread();    // 0x3DF208
    void Attach(int threadId);       // 0x3E2310
    void SetPriority(int priority);  // 0x3E24B8
    void Suspend();                  // 0x3E2470  sleeps if it is the caller
    void *GetStack();                // 0x3E2510  the kernel's record of it
    int GetStackSize();              // 0x3E2538
};

// Wii: _threadList, every EThread that has a kernel thread, newest at the head.
struct EThreadList {
    EThread *mHead; // 0x00
    EThread *mTail; // 0x04
};
extern EThreadList _threadList; // 0x531210

#endif
