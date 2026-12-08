#ifndef BASE_NGC_EEKERNEL_H
#define BASE_NGC_EEKERNEL_H

// The EE kernel's thread calls the engine uses, from Sony's libkernel. Each is a two-word
// stub that loads its syscall number into v1 (0x20 CreateThread up to 0x2F GetThreadId,
// the standard EE numbering) and executes syscall.
extern "C" {
int DeleteThread(int thid);     // 0x482370, syscall 0x21
void ExitDeleteThread(void);    // 0x4823A0, syscall 0x24
int TerminateThread(int thid);  // 0x4823B0, syscall 0x25
int GetThreadId(void);          // 0x482450, syscall 0x2F
}

#endif
