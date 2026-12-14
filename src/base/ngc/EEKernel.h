#ifndef BASE_NGC_EEKERNEL_H
#define BASE_NGC_EEKERNEL_H

// The EE kernel's thread calls the engine uses, from Sony's libkernel. Each is a two-word
// stub that loads its syscall number into v1 (0x20 CreateThread up to 0x2F GetThreadId,
// the standard EE numbering) and executes syscall.
// libkernel's ThreadParam, what CreateThread takes (Sony's field names).
struct ThreadParam {
    int status;               // 0x00
    void (*entry)(void *);    // 0x04
    void *stack;              // 0x08
    int stackSize;            // 0x0C
    void *gpReg;              // 0x10
    int initPriority;         // 0x14
    int currentPriority;      // 0x18
    unsigned int attr;        // 0x1C
    unsigned int option;      // 0x20  passed to entry
    int waitType;             // 0x24
    int waitId;               // 0x28
    int wakeupCount;          // 0x2C
};

// libkernel's SemaParam, what CreateSema takes (Sony's field names).
struct SemaParam {
    int count;          // 0x00
    int maxCount;       // 0x04
    int initCount;      // 0x08
    int numWaitThreads; // 0x0C
    unsigned int attr;  // 0x10
    unsigned int option; // 0x14
};

extern "C" {
// The linker's gp value (0x512670), which every new thread needs.
extern char _gp;
int CreateThread(ThreadParam *param); // 0x482360, syscall 0x20
int DeleteThread(int thid);     // 0x482370, syscall 0x21
void ExitDeleteThread(void);    // 0x4823A0, syscall 0x24
int TerminateThread(int thid);  // 0x4823B0, syscall 0x25
int GetThreadId(void);          // 0x482450, syscall 0x2F
int CreateSema(SemaParam *param); // 0x482560, syscall 0x40
int DeleteSema(int semid);        // 0x482570, syscall 0x41
// libkernel's DI and EI: interrupts off (waiting until the status register shows it) and
// back on. Each returns whether interrupts were on before.
int DI(void); // 0x4894F0
int EI(void); // 0x489540
}

#endif
