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
// functions are the Wii vtable's 36, in order; iResFile's own bodies are the destructor,
// _dyncastimpl, GetByIDAndLanguage (slot 18), GetLanguage (23) and AddWithLanguage (31).
// Return types the PS2 code does not show are int.
class iResFile {
public:
    u8 pad_0x0[0x4];
    s32 field_0x4; // 0x04  the last error (SetError)
    ResFileData *field_0x8; // 0x08  Wii: GetResFileData

    // Wii: iResFile::OpenFlags. Bit 0 creates a file that will not open, bit 1 deletes it first.
    enum OpenFlags { };

    s32 GetError();
    ResFileData *GetResFileData() const { return field_0x8; }
    void SetError(int value);
    // Frees a resource's data once the file has let go of it.
    void Release(Memory::HandleNode *node);
    int Open(const StringBuffer &name, OpenFlags flags);

    virtual ~iResFile();
    virtual iResFile *_dyncastimpl(SCID id);
    virtual int Create(const StringBuffer &name);
    virtual int Delete(const StringBuffer &name);
    virtual int Open(const StringBuffer &name);
    virtual int CloseForReopen();
    virtual int Reopen();
    virtual int Close();
    virtual int Update();
    virtual int Writable();
    virtual int GetFileName(StringBuffer &name);
    virtual int ValidFile();
    virtual int CountTypes();
    virtual int GetIndType(s16 index);
    virtual int Count(int type);
    virtual Memory::HandleNode *GetByID(int type, s16 id, ResCallback callback);
    virtual Memory::HandleNode *GetByName(int type, const StringBuffer &name, ResCallback callback);
    virtual Memory::HandleNode *GetByIndex(int type, s16 index, ResCallback callback);
    virtual Memory::HandleNode *GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback);
    virtual void GetName(Memory::HandleNode *node, StringBuffer &name); // void: IFFSlotDescList's vtable load
    virtual int GetResType(Memory::HandleNode *node);
    virtual void GetID(Memory::HandleNode *node, s16 *id); // void: GetLanguage's vtable load
    virtual int GetIndex(Memory::HandleNode *node, s16 *index);
    virtual int GetLanguage(Memory::HandleNode *node);
    virtual int FindUniqueName(int type, StringBuffer &name);
    virtual int FindUniqueID(int type);
    virtual void Detach(Memory::HandleNode *node); // void: Release's vtable load
    virtual int Load(Memory::HandleNode *node);
    virtual int IsLittleEndian(Memory::HandleNode *node);
    virtual int SetID(Memory::HandleNode *node, s16 id);
    virtual int Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a);
    virtual void AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name,
                                 char language, bool a);
    virtual int Write(Memory::HandleNode *node);
    virtual int Remove(Memory::HandleNode *node);
    virtual int SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language);
    virtual int TypeWritable(u32 type);
};

#endif
