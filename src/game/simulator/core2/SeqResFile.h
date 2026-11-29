#ifndef GAME_SIMULATOR_CORE2_SEQRESFILE_H
#define GAME_SIMULATOR_CORE2_SEQRESFILE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/iResFile.h"

// Wii: ChainResFile, a resource file made of a chain of files, in core's unit (0x1ECE38 to
// 0x248610). Declared here only for its overrides, so that the vtables of the classes below
// check: every slot SeqResFile's Wii vtable gives to ChainResFile. Its fields are not known.
// Move it to its own header in core when that area writes it.
class ChainResFile : public iResFile {
public:
    int CloseForReopen();
    int Reopen();
    int Update();
    int Writable();
    int ValidFile();
    int CountTypes();
    int GetIndType(s16 index);
    int Count(int type);
    Memory::HandleNode *GetByID(int type, s16 id, ResCallback callback);
    Memory::HandleNode *GetByName(int type, const StringBuffer &name, ResCallback callback);
    Memory::HandleNode *GetByIndex(int type, s16 index, ResCallback callback);
    Memory::HandleNode *GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback);
    void GetName(Memory::HandleNode *node, StringBuffer &name);
    int GetResType(Memory::HandleNode *node);
    void GetID(Memory::HandleNode *node, s16 *id);
    int GetIndex(Memory::HandleNode *node, s16 *index);
    int GetLanguage(Memory::HandleNode *node);
    int FindUniqueName(int type, StringBuffer &name);
    int FindUniqueID(int type);
    void Detach(Memory::HandleNode *node);
    int Load(Memory::HandleNode *node);
    int IsLittleEndian(Memory::HandleNode *node);
    int SetID(Memory::HandleNode *node, s16 id);
    int Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a);
    void AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name,
                         char language, bool a);
    int Write(Memory::HandleNode *node);
    int Remove(Memory::HandleNode *node);
    int SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language);
    int TypeWritable(u32 type);
};

// Wii: SeqResFile, a ChainResFile over a sequence of files, and the kinds of it the game
// opens. Each overrides _dyncastimpl with its own class ID.
class SeqResFile : public ChainResFile {
public:
    iResFile *_dyncastimpl(SCID id); // 0xE
    int Create(const StringBuffer &name);
    int Delete(const StringBuffer &name);
    int Open(const StringBuffer &name); // 0x1BE600, by EdithResFile::Open's call
    int Close();
    int GetFileName(StringBuffer &name);
    // 0x1E0490: StdResFile's and ObjResFile's destructors call it (the names list has it as
    // EdithResFile's, whose Wii destructor also calls SeqResFile's).
    virtual ~SeqResFile();
};

class StdResFile : public SeqResFile {
public:
    iResFile *_dyncastimpl(SCID id); // 0xD
    int Open(const StringBuffer &name); // 0x1C16E8
    // No destructor declared: the game's (0x1D91E8) is the implicit one, which g++ emits
    // without the vtable store an empty declared one has. It goes to a link-once section,
    // which tools/verify.py does not read, so it is not listed.
};

// Wii: an object file, which tells the object folder when it opens and closes. Its vtable is
// 0x4B7B00 (the destructor stores it).
class ObjResFile : public StdResFile {
public:
    iResFile *_dyncastimpl(SCID id); // 0xC
    int Open(const StringBuffer &name);
    ~ObjResFile();
};

// Wii: EdithResFile, the editor's resource file.
class EdithResFile : public SeqResFile {
public:
    int Open(const StringBuffer &name);
};

#endif
