#ifndef APT_H
#define APT_H

// Free functions of Apt.cpp. Only what callers use is declared.

// Wii: walks gpZombieVector and frees the clips whose zombie count reached zero.
void AptUpdateZombieVector(bool force); // 0x3636E0

// Wii: AptSavedInputRecord, one entry of the input recorder: the tick and what happened.
struct AptSavedInputRecord {
    int mTick; // 0x0
    int mType; // 0x4: 3 is a screen grab
};

// Wii: AptUserFunctions (0xAC bytes on the Wii), the callbacks the game hands Apt. Only the
// slots the PS2 code calls are named; the names are ours, from the Wii caller.
struct AptUserFunctions {
    void *mUnknown0[6];                                          // 0x00
    void (*mSaveInput)(AptSavedInputRecord *record, int count);  // 0x18
    void (*mScreenGrab)(const char *name);                       // 0x1C
    void *mUnknown20[4];                                         // 0x20
    // Wii doFSCommand: the command after the "FSCommand:" prefix, and its argument.
    void (*mFSCommand)(const char *command, const char *args);   // 0x30
};

extern AptUserFunctions gAptFuncs;  // 0x529820
extern int gnCurTick;               // 0x529934
extern int gbSavedInputsEnabled;    // 0x49DF6C

void _addScreenGrabToSavedInputs(); // 0x3619D0

#endif
