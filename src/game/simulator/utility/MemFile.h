#ifndef GAME_SIMULATOR_UTILITY_MEMFILE_H
#define GAME_SIMULATOR_UTILITY_MEMFILE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/utility/StackString.h"

// Wii: MemFile, a whole file held in memory: Open reads it all through CTGFileManager, the
// blocks read and write the copy, and Flush (or Close, when it changed) writes it back. The
// buffer grows in 4 KB steps. Its only virtual is the destructor, so the vptr sits after the
// fields (vtable 0x4BDCA8, which the constructor stores). Wii keeps a StackString<1024> name and
// two flag bytes; PS2's offsets make the name StackString<260> and the flags words.
// The errors: -47 already open, -49 not open, -45 not writable, -43 exists, -42 not created,
// -40 not there, -39 not deleted, -46 out of memory, -48 read past the end, -50 bad argument
// or no file.
class MemFile {
public:
    StackString<260> mName; // 0x000
    int mWritable;          // 0x10c  Wii byte 0x408; Open sets it
    int mDirty;             // 0x110  Wii byte 0x409; a write sets it, Flush clears it
    u8 *mData;              // 0x114  Wii 0x40c
    u32 mCapacity;          // 0x118  Wii 0x410, a multiple of 4 KB
    u32 mPos;               // 0x11c  Wii 0x414
    u32 mSize;              // 0x120  Wii 0x418

    MemFile();                                      // 0x2627E8
    virtual ~MemFile();                             // 0x262840
    int Open(const StringBuffer &name);             // 0x2606B8
    int Flush();                                    // 0x2607D8
    int WriteBlock(const void *data, int *size);    // 0x2624D0, size is cut to what was written
    int GetFileSize(int *size);                     // 0x262638
    int SetFileSize(int size);                      // 0x262680
    int Create(const StringBuffer &name);           // 0x2626F8
    int Delete(const StringBuffer &name);           // 0x262770
    int Close();                                    // 0x2628A0
    int ReadBlock(void *data, int *size);           // 0x262920, size is cut to what was read
    int SetPos(int position);                       // 0x2629D8
    int ValidFile();                                // 0x262A28, open
    int GetFileName(StringBuffer &name);            // 0x262A38
    void SetFileName(const StringBuffer &name);     // 0x262A90
};

#endif
