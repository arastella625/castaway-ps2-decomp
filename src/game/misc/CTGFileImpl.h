#ifndef GAME_MISC_CTGFILEIMPL_H
#define GAME_MISC_CTGFILEIMPL_H

#pragma interface

#include "common/types.h"
#include "game/simulator/utility/StackString.h"

// The engine's C file layer (Wii base/ngc). Only what CTGFileImpl calls.
struct EFILE;
extern "C" {
void efclose(EFILE *file);                                   // 0x3E1C90
int efread(void *buffer, int size, int count, EFILE *file);  // 0x3E1CC0
int efseek(EFILE *file, long offset, int whence);            // 0x3E1CF0
long eftell(EFILE *file);                                    // 0x3E1D58
}

// Wii: CTGFile, the abstract file the game's data readers take. Only a vptr, so it sits at 0.
// PS2 vtable 0x4B3E98: its destructor (0x19DB38) stores it; every other slot is pure.
class CTGFile {
public:
    virtual ~CTGFile() {}
    virtual int Read(void *buffer, int size) = 0;
    virtual int Write(void *buffer, int size) = 0;
    virtual int Seek(int position) = 0;
    virtual int Tell() = 0;
    virtual int GetSize() = 0;
    virtual int SetSize(int size) = 0;
    virtual bool IsWritable() = 0;
    virtual bool ReadBytes(u8 *buffer, int size) = 0;
    virtual bool WriteBytes(u8 *buffer, int size) = 0;
    virtual bool ReadByte(u8 *value) = 0;
    virtual bool WriteByte(u8 value) = 0;
    virtual bool ReadInteger(int *value) = 0;
    virtual bool WriteInteger(int value) = 0;
    virtual bool ReadFloat(f32 *value) = 0;
    virtual bool WriteFloat(f32 value) = 0;
    virtual bool ReadString(char *buffer, int size) = 0;
    virtual bool WriteString(const char *text) = 0;
    virtual int Flush() = 0;
    virtual int FlushCache() = 0;
    virtual const char *GetName() = 0;
};

// Wii: CTGFileImpl, a read-only CTGFile over an engine file. Wii keeps a StackString<1024>
// name; PS2's handle at 0x110 makes it StackString<260>. PS2 vtable 0x4B3DE0: the
// destructor (0x19DB90) stores it.
class CTGFileImpl : public CTGFile {
public:
    StackString<260> mName; // 0x004
    EFILE *mFile;           // 0x110

    // Wii: the same two arguments; inlined on PS2 (CTGFileManager::OpenFile).
    inline CTGFileImpl(EFILE *file, const StringBuffer &name);

    virtual ~CTGFileImpl();
    virtual int Read(void *buffer, int size);
    virtual int Write(void *buffer, int size);
    virtual int Seek(int position);
    virtual int Tell();
    virtual int GetSize();
    virtual int SetSize(int size);
    virtual bool IsWritable();
    virtual bool ReadBytes(u8 *buffer, int size);
    virtual bool WriteBytes(u8 *buffer, int size);
    virtual bool ReadByte(u8 *value);
    virtual bool WriteByte(u8 value);
    virtual bool ReadInteger(int *value);
    virtual bool WriteInteger(int value);
    virtual bool ReadFloat(f32 *value);
    virtual bool WriteFloat(f32 value);
    virtual bool ReadString(char *buffer, int size);
    virtual bool WriteString(const char *text);
    virtual int Flush();
    virtual int FlushCache();
    virtual const char *GetName();
};

// Wii: CTGFileManager, which opens CTGFiles by name. Only what MemFile calls (round 10, core2);
// the one instance is the Wii's static sTheMgr, reached on PS2 by its address (0x50FE60).
class CTGFileManager {
public:
    CTGFile *OpenFile(const char *name, bool writable); // 0x19E050
    void ReleaseFile(CTGFile *file);                     // 0x19E110
    bool CreateFile(const char *name);                   // 0x19E148, always true on PS2
    bool DeleteFile(const char *name);                   // 0x19E150, always true on PS2
    bool FileExists(const char *name);                   // 0x19E158

    static CTGFileManager sTheMgr;
};

// Wii: GetCTGFileManager, inlined on PS2.
inline CTGFileManager *GetCTGFileManager()
{
    return &CTGFileManager::sTheMgr;
}

#endif
