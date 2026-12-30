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

// ThreadParam's status, from ReferThreadStatus (Sony's names).
enum {
    THS_RUN = 0x01,
    THS_READY = 0x02,
    THS_WAIT = 0x04,
    THS_SUSPEND = 0x08,
    THS_WAITSUSPEND = 0x0C,
    THS_DORMANT = 0x10
};

extern "C" {
// The linker's gp value (0x512670), which every new thread needs.
extern char _gp;
int CreateThread(ThreadParam *param); // 0x482360, syscall 0x20
int DeleteThread(int thid);     // 0x482370, syscall 0x21
void ExitDeleteThread(void);    // 0x4823A0, syscall 0x24
int TerminateThread(int thid);  // 0x4823B0, syscall 0x25
int StartThread(int thid, void *arg);          // 0x4833A8, libkernel's wrapper
int ChangeThreadPriority(int thid, int prio);  // 0x4823F0, syscall 0x29
int GetThreadId(void);          // 0x482450, syscall 0x2F
int ReferThreadStatus(int thid, ThreadParam *param); // 0x482460, syscall 0x30
int SleepThread(void);          // 0x482480, syscall 0x32
int WakeupThread(int thid);     // 0x482490, syscall 0x33
int SuspendThread(int thid);    // 0x4824D0, syscall 0x37
int ResumeThread(int thid);     // 0x4824F0, syscall 0x39
void DelayThread(int microseconds); // 0x4832E0, libkernel's; the name is Sony's IOP one
int CreateSema(SemaParam *param); // 0x482560, syscall 0x40
int DeleteSema(int semid);        // 0x482570, syscall 0x41
int SignalSema(int semid);        // 0x482580, syscall 0x42
int iSignalSema(int semid);       // 0x482590, syscall 0x43
int WaitSema(int semid);          // 0x4825A0, syscall 0x44
// libkernel's DI and EI: interrupts off (waiting until the status register shows it) and
// back on. Each returns whether interrupts were on before.
int DI(void); // 0x4894F0
int EI(void); // 0x489540
}

// The kernel header's inline forms: interrupts off, tried until the status register's EIE bit
// is clear, and back on.
inline void DisableInterrupts()
{
    unsigned int status;
    do {
        __asm__ __volatile__("di");
        __asm__ __volatile__("sync.p");
        __asm__ __volatile__("mfc0 %0,$12" : "=r"(status));
    } while (status & 0x10000);
}
inline void EnableInterrupts()
{
    __asm__ __volatile__("ei");
}

#endif
