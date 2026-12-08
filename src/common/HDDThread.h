#ifndef COMMON_HDDTHREAD_H
#define COMMON_HDDTHREAD_H

// Wii: HDDThread and its instance g_hddThread. Only what the decompiled code uses is declared.
class HDDThread {
public:
    void SetPriorityHigh(); // 0x456440
    void SetPriorityLow();  // 0x456498
};
extern HDDThread g_hddThread; // 0x5A8340

#endif
