#ifndef GAME_SIMULATOR_CORE_NGHRESFILE_H
#define GAME_SIMULATOR_CORE_NGHRESFILE_H

#include "common/types.h"

#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/utility/StringBuffer.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// One resource in a type's list (Wii: NghResFile::NghResFileWriteInfo; FindListByResType returns
// the list's head). Field names ours. The constructor and destructor are inline on PS2 (Add).
struct NghResNode {
    NghResNode *mNext;         // 0x00
    Memory::HandleNode *mData; // 0x04  what GetByID returns
    u16 mID;                   // 0x08

    NghResNode()
    {
        mNext = 0;
        mData = 0;
        mID = 0;
    }
    ~NghResNode()
    {
        Memory::HFree(mData);
        mData = 0;
        mNext = 0;
    }
};

class NghResFile {
public:
    u8 pad_0x0[0x14];
    StringBuffer mFileName;  // 0x14  Wii: GetFileName copies it out
    u8 pad_0x1c[0x114];
    // The resource lists, one per type: FindListByResType picks the array by which table the
    // type is in. The house lists are per house. Wii 0x42C to 0x438. Names ours.
    int mHouse;                  // 0x130
    NghResNode **mNghLists;      // 0x134
    NghResNode ***mHouseLists;   // 0x138
    NghResNode **mUserLists;     // 0x13c
    NghResNode *mCurrent;    // 0x140  GetID reads it whatever the handle (Wii 0x43C)
    u32 field_0x144;         // 0x144
    void **mThumbnails;      // 0x148  s_nNumThumbnails of them; reset clears them (Wii 0x444)

    void reset();                               // 0x2083E8
    // Wii: DeleteList, inlined on PS2 (reset).
    static inline void DeleteList(NghResNode *node);
    static int s_nNumThumbnails; // 0x4927B8
    NghResNode **FindListByResType(u32 type);   // 0x2086C0
    // Puts a handle in its type's list under the ID, replacing the one there; an empty handle
    // takes the ID out of the list instead.
    void Add(Memory::HandleNode *handle, int type, s16 id, const StringBuffer &name, bool a); // 0x207BE0
    // Wii: GetNghIndex, GetHouseIndex and GetUserIndex, inlined on PS2: a type's place in its
    // table, or -1.
    inline int GetNghIndex(u32 type);
    inline int GetHouseIndex(u32 type);
    inline int GetUserIndex(u32 type);
    // The resource types of each kind of list, by four-character code. Defined in the game's
    // data, not here: rebuild.py checks a function's own .rodata as a string, and these words
    // run into the next string without a NUL.
    static const u32 sNghTypes[4];   // 0x4B9D80: NGBH NBRS TATT FAMI
    static const u32 sHouseTypes[6]; // 0x4B9D90: SIMI HOUS Arry Objt ObjM DUMP
    static const u32 sUserTypes[2];  // 0x4B9DA8: User thmb
    int Create(const StringBuffer &name);
    void GetFileName(StringBuffer &name);
    s16 Count(int type);
    void *GetByID(int type, s16 id, void (*callback)(void *, int));
    void *GetByName(int type, const StringBuffer &name, void (*callback)(void *, int)); // 0x252890
    void *GetByIndex(int type, s16 index, void (*callback)(void *, int)); // 0x252898
    void GetID(Memory::HandleNode *node, s16 *id);
    int Delete(const StringBuffer &a);
    int Open(const StringBuffer &a);
    int CloseForReopen();
    int Reopen();
    int Close();
    void Update();
    int Writable();
    int ValidFile();
    int CountTypes();
    int GetIndType(s16 a);
    void GetName(Memory::HandleNode *a, StringBuffer &b);
    int GetResType(Memory::HandleNode *a);
    void GetIndex(Memory::HandleNode *a, s16 *b);
    void FindUniqueName(int a, StringBuffer &b);
    int FindUniqueID(int a);
    void Detach(Memory::HandleNode *a);
    void Load(Memory::HandleNode *a);
    bool IsLittleEndian(Memory::HandleNode *a);
    void SetID(Memory::HandleNode *a, s16 b);
    void Write(Memory::HandleNode *a);
    void Remove(Memory::HandleNode *a);
    void SetInfo(Memory::HandleNode *a, s16 b, const StringBuffer &c, char d);

    // Wii: GetNumHouses, static; PS2 inlines it as a read of this word. Unsigned: the lot
    // list's index test is sltu (MMUTarget::GetLotListItemName). The variable's name is ours.
    static u32 sNumHouses; // 0x4927BC
    static u32 GetNumHouses() { return sNumHouses; }
    // Wii: s_nNumSimsPerFamily and GetNumSimsPerFamily, inlined the same way; unsigned, as
    // the divu in CAFTarget::EnterSimSelectorMode shows.
    static u32 s_nNumSimsPerFamily; // 0x4927C4
    static u32 GetNumSimsPerFamily() { return s_nNumSimsPerFamily; }
};

#endif
