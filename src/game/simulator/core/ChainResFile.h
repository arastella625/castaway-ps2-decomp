#ifndef GAME_SIMULATOR_CORE_CHAINRESFILE_H
#define GAME_SIMULATOR_CORE_CHAINRESFILE_H

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core2/iResFile.h"

// Wii: ChainMemberFile, one file of the chain, with the resource types TypeWritable looks for.
// The two field names after mFile are ours.
struct ChainMemberFile {
    iResFile *mFile;                                // 0x00
    eastl::vector<u32, eastl::allocator> mTypes;    // 0x04
    bool mTypesExcluded; // 0x14  set: mTypes lists the types this file does not take
};
STATIC_ASSERT(ChainMemberFile_size, sizeof(ChainMemberFile) == 0x18);

// Wii: ChainResFile, up to eight resource files searched in order: the first in use ends the
// list. Each call clears the error first; the lookups set -99 and take each member's error
// until one succeeds. vtable 0x4BBF60.
class ChainResFile : public iResFile {
public:
    ChainMemberFile mFiles[8]; // 0x10

    // Declared first so that GCC 2.95 emits the vtable with this function, which src/ builds only
    // under NON_MATCHING: the game's vtable is then the one the destructor refers to. It is this
    // class's own slot (35); overrides keep their base slots whatever the order.
    virtual int TypeWritable(u32 type);                               // 0x1ED6B8, slot 35
    virtual ~ChainResFile();                                          // 0x247358
    virtual iResFile *_dyncastimpl(SCID id);                          // 0x246188
    virtual int CloseForReopen();                                     // 0x247658
    virtual int Reopen();                                             // 0x247710
    virtual int Close();                                              // 0x2475A0
    virtual void Update();                                            // 0x2477C8
    virtual int Writable();                                           // 0x2478C0
    virtual int ValidFile();                                          // 0x247940
    virtual s16 CountTypes();                                         // 0x1ECE38
    virtual int GetIndType(s16 index);                                // 0x1ED078
    virtual s16 Count(int type);                                      // 0x247AB8
    virtual Memory::HandleNode *GetByID(int type, s16 id, ResCallback callback); // 0x247CB8
    virtual Memory::HandleNode *GetByName(int type, const StringBuffer &name, ResCallback callback); // 0x247CF0
    virtual Memory::HandleNode *GetByIndex(int type, s16 index, ResCallback callback); // 0x1ED188
    virtual Memory::HandleNode *GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback); // 0x247B88
    virtual void GetName(Memory::HandleNode *node, StringBuffer &name); // 0x247E10
    virtual int GetResType(Memory::HandleNode *node);                 // 0x247F00
    virtual void GetID(Memory::HandleNode *node, s16 *id);            // 0x247FF8
    virtual void GetIndex(Memory::HandleNode *node, s16 *index);      // 0x2481B8
    virtual char GetLanguage(Memory::HandleNode *node);               // 0x2479C0
    virtual void FindUniqueName(int type, StringBuffer &name);        // 0x2482A8
    virtual int FindUniqueID(int type);                               // 0x248388
    virtual void Detach(Memory::HandleNode *node);                    // 0x2483E8
    virtual void Load(Memory::HandleNode *node);                      // 0x2484C8
    virtual bool IsLittleEndian(Memory::HandleNode *node);            // 0x2480E8
    virtual void SetID(Memory::HandleNode *node, s16 id);             // 0x2484E8
    virtual void Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a); // 0x2485D8
    virtual void Write(Memory::HandleNode *node);                     // 0x1ED508
    virtual void Remove(Memory::HandleNode *node);                    // 0x1ED5E0
    virtual void SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language); // 0x248610
    virtual void AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, char language, bool a); // 0x1ED2E0

    void AddFile(iResFile *file);           // 0x1ECD80  Wii's name
    void RemoveFile(const iResFile *file);  // 0x247420
    // Wii: AddProhibitedType and AddExclusiveType, a type the file does not take, or one of the
    // only types it takes. Each does nothing once the file has a list of the other kind.
    void AddProhibitedType(const iResFile *file, u32 type); // 0x248720
    void AddExclusiveType(const iResFile *file, u32 type);  // 0x2487C8
    s16 CountFiles();                       // 0x2474F8
    void BuildTypeVector(eastl::vector<int, eastl::allocator> &types); // 0x1ECED0
    iResFile *GetFile(s16 index);           // 0x247538
};

#endif
