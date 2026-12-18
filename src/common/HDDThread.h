#ifndef COMMON_HDDTHREAD_H
#define COMMON_HDDTHREAD_H

#include "base/ngc/EThread.h"
#include "common/StringFunctions.h"

// Wii: HDDThread and its instance g_hddThread. Only what the decompiled code uses is declared.
class HDDThread : public EThread {
public:
    // One archive on the HDD cache; there are 32.
    struct Archive {
        const char *mName; // 0x00
        int field_0x4;     // 0x04
        u8 pad_0x8[0x8];
        bool mIsCurrent;   // 0x10

        bool IsNamed(const char *name) const
        {
            if (name && mName)
                return stricmp(mName, name) == 0;
            return false;
        }
        bool IsCurrent() const
        {
            bool current = false;
            if (field_0x4 && mName)
                current = mIsCurrent;
            return current;
        }
    };
    Archive mArchives[32]; // 0x24

    const Archive &GetArchive(int index) const { return mArchives[index]; }
    int FindArc(const char *name) const
    {
        for (int i = 0; i < 32; i++) {
            if (mArchives[i].IsNamed(name))
                return i;
        }
        return -1;
    }
    void SetPriorityHigh(); // 0x456440
    void SetPriorityLow();  // 0x456498
    // Wii: whether the HDD cache holds the current copy of this archive.
    bool ArcIsCurrent(const char *name); // 0x456368
    bool ArcIsCurrent(int index);        // 0x4563F0
};
extern HDDThread g_hddThread; // 0x5A8340

#endif
