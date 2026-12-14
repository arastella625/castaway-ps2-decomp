#ifndef GAME_SIMULATOR_CORE2_IRESFILE_H
#define GAME_SIMULATOR_CORE2_IRESFILE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/utility/StringBuffer.h"
#include "game/simulator/core2/ResFileData.h"

namespace Memory { class HandleNode; }

// Wii: SCID, a class ID for the resource file family's own dynamic cast. 0x10 is iResFile,
// 0xE SeqResFile, 0xD StdResFile, 0xC ObjResFile.
enum SCID { };

// Wii: the callback a lookup passes on (PFPvi_v).
typedef void (*ResCallback)(void *, int);

// Wii: iResFile, the abstract resource file: ChainResFile derives from it, SeqResFile from that,
// and StdResFile, ObjResFile and EdithResFile from SeqResFile. It has no polymorphic base, so
// g++ puts the vptr after its fields, at +0xC, where every call through it reads. The virtual
// functions are the Wii vtable's first 35 (the 36th, TypeWritable, is ChainResFile's own: NghResFile
// has no such slot), in the order of ChainResFile's vtable (0x4BBF60) and
// NghResFile's (0x4BC170). Slots both subclasses override are pure here; iResFile's own bodies
// are the destructor (0x1DF988), _dyncastimpl (0x1D89F0), GetByIDAndLanguage (slot 18),
// GetLanguage (23) and AddWithLanguage (31). Return types come from ChainResFile's matched
// overrides; the lookups return the node (IFFSlotDescList's callers keep it as one).
class iResFile {
public:
    // Wii: the next open file in sFileList (Link puts each new file at the head).
    u32 field_0x0; // 0x00
    s32 field_0x4; // 0x04  the last error (SetError)
    ResFileData *field_0x8; // 0x08  Wii: GetResFileData

    // Wii: iResFile::OpenFlags. Bit 0 creates a file that will not open, bit 1 deletes it first.
    enum OpenFlags { };

    // Wii: every file made is linked into one list, newest first, until its destructor.
    static iResFile *sFileList; // 0x4923D0

    iResFile(); // 0x1DF938
    // Wii: Link and Unlink, inlined on PS2 into the constructor and destructor.
    void Link()
    {
        field_0x0 = (u32)sFileList;
        sFileList = this;
    }
    void Unlink()
    {
        iResFile **link = &sFileList;
        while (*link) {
            if (*link == this) {
                *link = (iResFile *)field_0x0;
                return;
            }
            link = (iResFile **)*link;
        }
    }

    s32 GetError();
    ResFileData *GetResFileData() const { return field_0x8; }
    void SetError(int value);
    // Frees a resource's data once the file has let go of it.
    void Release(Memory::HandleNode *node);
    int Open(const StringBuffer &name, OpenFlags flags);

    virtual ~iResFile();                                              // slot 0
    virtual iResFile *_dyncastimpl(SCID id);                          // slot 1
    virtual int Create(const StringBuffer &name) = 0;                 // slot 2
    virtual int Delete(const StringBuffer &name) = 0;                 // slot 3
    virtual int Open(const StringBuffer &name) = 0;                   // slot 4
    virtual int CloseForReopen() = 0;                                 // slot 5
    virtual int Reopen() = 0;                                         // slot 6
    virtual int Close() = 0;                                          // slot 7
    virtual void Update() = 0;                                        // slot 8
    virtual int Writable() = 0;                                       // slot 9
    virtual void GetFileName(StringBuffer &name) = 0;                 // slot 10
    virtual int ValidFile() = 0;                                      // slot 11
    virtual s16 CountTypes() = 0;                                     // slot 12
    virtual int GetIndType(s16 index) = 0;                            // slot 13
    virtual s16 Count(int type) = 0;                                  // slot 14
    virtual Memory::HandleNode *GetByID(int type, s16 id, ResCallback callback) = 0; // slot 15
    virtual Memory::HandleNode *GetByName(int type, const StringBuffer &name, ResCallback callback) = 0; // slot 16
    virtual Memory::HandleNode *GetByIndex(int type, s16 index, ResCallback callback) = 0; // slot 17
    virtual Memory::HandleNode *GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback); // slot 18
    virtual void GetName(Memory::HandleNode *node, StringBuffer &name) = 0; // slot 19
    virtual int GetResType(Memory::HandleNode *node) = 0;             // slot 20
    virtual void GetID(Memory::HandleNode *node, s16 *id) = 0;        // slot 21
    virtual void GetIndex(Memory::HandleNode *node, s16 *index) = 0;  // slot 22
    virtual char GetLanguage(Memory::HandleNode *node);               // slot 23
    virtual void FindUniqueName(int type, StringBuffer &name) = 0;    // slot 24
    virtual int FindUniqueID(int type) = 0;                           // slot 25
    virtual void Detach(Memory::HandleNode *node) = 0;                // slot 26
    virtual void Load(Memory::HandleNode *node) = 0;                  // slot 27
    virtual bool IsLittleEndian(Memory::HandleNode *node) = 0;        // slot 28
    virtual void SetID(Memory::HandleNode *node, s16 id) = 0;         // slot 29
    virtual void Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a) = 0; // slot 30
    virtual void AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, char language, bool a); // slot 31
    virtual void Write(Memory::HandleNode *node) = 0;                 // slot 32
    virtual void Remove(Memory::HandleNode *node) = 0;                // slot 33
    virtual void SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language) = 0; // slot 34
};

#endif
