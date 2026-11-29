#ifndef GAME_SIMULATOR_CORE2_IRESFILE_H
#define GAME_SIMULATOR_CORE2_IRESFILE_H

#include "common/types.h"

namespace Memory { class HandleNode; }
class StringBuffer;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
enum SCID { };

// The virtual functions are in the order of ChainResFile's vtable (0x4BBF60) and NghResFile's
// (0x4BC170): GCC 2.95 puts the vptr after the 0xC bytes of fields, at 0x0C. Slots that both
// subclasses override are pure here; the five with an iResFile body are at 0x1DF988 (the
// destructor), 0x1D89F0, 0x1DFC48, 0x1DFB88 and 0x1DFBB8. Return types of slots with no
// decompiled body are guesses.
class iResFile {
public:
    u32 field_0x0; // 0x00
    s32 field_0x4; // 0x04  the error code
    u32 field_0x8; // 0x08

    s32 GetError();
    void SetError(int value);

    virtual ~iResFile();                                              // slot 0
    // Wii: SCID, a class ID for the resource file family's own dynamic cast. 0x10 is iResFile.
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
    virtual int CountTypes() = 0;                                     // slot 12
    virtual int GetIndType(s16 index) = 0;                            // slot 13
    virtual s16 Count(int type) = 0;                                  // slot 14
    virtual void *GetByID(int type, s16 id, void (*callback)(void *, int)) = 0; // slot 15
    virtual void *GetByName(int type, const StringBuffer &name, void (*callback)(void *, int)) = 0; // slot 16
    virtual void *GetByIndex(int type, s16 index, void (*callback)(void *, int)) = 0; // slot 17
    virtual void *GetByIDAndLanguage(int type, s16 id, char language, void (*callback)(void *, int)); // slot 18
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
