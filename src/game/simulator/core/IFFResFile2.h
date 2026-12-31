#ifndef GAME_SIMULATOR_CORE_IFFRESFILE2_H
#define GAME_SIMULATOR_CORE_IFFRESFILE2_H

#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/utility/MemFile.h"
#include "game/simulator/utility/StackString.h"

// "IFF FILE *.*:TYPE FOLLOWED BY SIZE" and a copyright line; a '*' stands for any character and the
// last four bytes are the map's offset. Name ours.
extern const u8 kIFFFileHeader[0x40]; // 0x492538

// Wii: IFFHeader, what stands before each block of an IFF file, big-endian there. The text is
// the resource's name.
struct IFFHeader {
    u32 mType;      // 0x00  'XXXX' for a block that is free
    int mSize;      // 0x04  with the header's own 0x4c
    s16 mID;        // 0x08
    s16 mFlags;     // 0x0a  bit 2 free, bit 4 little-endian data, bits 8 up the language
    char mName[64]; // 0x0c

    // Wii's name, inlined on PS2: to the machine's byte order, or back.
    void Swizzle()
    {
        Swizzle4(&mType);
        Swizzle4(&mSize);
        Swizzle2(&mID);
        Swizzle2(&mFlags);
    }

    // Wii's name, a function there. The length isn't used.
    void SetName(const StackString<64> &name)
    {
        name.length();
        strncpy(mName, name.c_str(), 63);
        mName[63] = 0;
    }
};

// Wii: GetLanguage(short), the flags' high byte.
inline char GetLanguage(s16 flags)
{
    return (flags & 0xff00) >> 8;
}

// Bit 4. The name is ours.
inline bool IsLittleEndian(s16 flags)
{
    return (flags & 0x10) != 0;
}

// Wii: IFFResNode, one resource of an open file. Wii's SetLanguage(short *, char) writes the
// flags' high byte.
class IFFResNode {
public:
    int mOffset;                // 0x00  of its header in the file, -1 before it is written
    int mID;                    // 0x04
    s16 mFlags;                 // 0x08  IFFHeader's
    s16 mFileFlags;             // 0x0a  the flags as the file has them; name ours
    Memory::HandleNode *mNode;  // 0x0c  its data, null until it is loaded
    StackString<64> mName;      // 0x10

    IFFResNode() : mOffset(-1), mID(-1), mFlags(-1), mFileFlags(-1), mNode(0) {}
    inline void DoStream(ReconBuffer *buffer, int version); // IFFResNodeStream.cpp
    void SetLanguage(s8 language) { mFlags = (u8)mFlags | (language << 8); }
};

// Wii: IFFResList, the resources of one type.
class IFFResList {
public:
    eastl::vector<IFFResNode, eastl::allocator> mNodes; // 0x00  Wii: its base class
    u32 mType;             // 0x10
    ResCallback mCallback; // 0x14  the last one a lookup passed; swaps a loaded resource's bytes

    IFFResList() : mNodes(eastl::allocator(0)), mType(0), mCallback(0) {}
    IFFResList(u32 type) : mNodes(eastl::allocator(0)), mType(type), mCallback(0) {}
    IFFResList(const IFFResList &other); // 0x24C3C8
    inline void DoStream(ReconBuffer *buffer, int version); // IFFResListStream.cpp
    IFFResNode *begin() { return mNodes.begin(); }
    IFFResNode *end() { return mNodes.end(); }
    int size() const { return mNodes.size(); }
};

// Wii: IFFResMap, every resource of an open file by type. Types and resources count from 1 in
// the lookups by index. The functions with a body here are inlined on PS2.
class IFFResMap {
public:
    eastl::vector<IFFResList, eastl::allocator> mLists; // 0x00  Wii: its base class
    int mFragSize; // 0x10  Wii: SetFragSize; the bytes of free blocks in the file

    IFFResList *begin() { return mLists.begin(); }
    IFFResList *end() { return mLists.end(); }
    IFFResMap() : mLists(eastl::allocator(0)), mFragSize(0) {}
    void AddToFragSize(int size) { mFragSize += size; }
    int GetFragSize() const { return mFragSize; }
    void SetFragSize(int size) { mFragSize = size; }
    int CountTypes() const { return mLists.size(); }

    IFFResList *GetResList(u32 type, bool create); // 0x1F53F8, end() when there is none
    IFFResNode *MakeNewNode(u32 type);             // 0x1F5510
    // Wii: DoStream. The free bytes, then the lists.
    void DoStream(ReconBuffer *buffer, int version); // 0x24C540
    void RemoveNode(IFFResNode *node);             // 0x1F5620
    void RemoveAllNodes();                         // 0x1F57D0  Wii's names, both
    void RemoveAllNodesOfType(u32 type);           // 0x1F5880

    // Wii: FreeAllHandles. The resources' data goes; the nodes stay.
    void FreeAllHandles()
    {
        for (IFFResList *list = begin(); list != end(); ++list) {
            for (IFFResNode *node = list->begin(); node != list->end(); ++node) {
                if (node->mNode)
                    Memory::HFree(node->mNode);
            }
        }
    }

    // Wii: GetNode(unsigned int, int, callback), the one in language 0.
    IFFResNode *GetNode(u32 type, int id, ResCallback callback)
    {
        IFFResList *list = GetResList(type, false);
        if (list == end())
            return 0;
        if (callback)
            list->mCallback = callback;
        for (IFFResNode *node = list->begin(); node != list->end(); ++node) {
            if (node->mID == id && GetLanguage(node->mFlags) == 0)
                return node;
        }
        return 0;
    }

    // The resource at this offset of the file is now that many bytes further up.
    int UpdateOffset(int offset, int by)
    {
        if (by < 0)
            return 0;
        for (IFFResList *list = begin(); list != end(); ++list) {
            for (IFFResNode *node = list->begin(); node != list->end(); ++node) {
                if (node->mOffset == offset) {
                    node->mOffset -= by;
                    return 1;
                }
            }
        }
        return 0;
    }

    int CountNodes(u32 type)
    {
        IFFResList *list = GetResList(type, false);
        if (list == end())
            return 0;
        return list->size();
    }

    u32 GetIndexedType(int index)
    {
        if (index >= 1 && index <= CountTypes())
            return begin()[index - 1].mType;
        return 0;
    }

    IFFResNode *GetNode(Memory::HandleNode *handle, u32 *type, ResCallback callback)
    {
        for (IFFResList *list = begin(); list != end(); ++list) {
            for (IFFResNode *node = list->begin(); node != list->end(); ++node) {
                if (node->mNode == handle) {
                    if (callback)
                        list->mCallback = callback;
                    *type = list->mType;
                    return node;
                }
            }
        }
        *type = 0;
        return 0;
    }

    // Without a resource in that language, the one in language 0.
    IFFResNode *GetNodeWithLanguage(u32 type, int id, s8 language, ResCallback callback)
    {
        IFFResList *list = GetResList(type, false);
        if (list == end())
            return 0;
        if (callback)
            list->mCallback = callback;
        IFFResNode *node;
        if (language) {
            for (node = list->begin(); node != list->end(); ++node) {
                if (node->mID == id && GetLanguage(node->mFlags) == language)
                    return node;
            }
        }
        for (node = list->begin(); node != list->end(); ++node) {
            if (node->mID == id && GetLanguage(node->mFlags) == 0)
                return node;
        }
        return 0;
    }

    IFFResNode *GetNode(u32 type, const StackString<64> &name, ResCallback callback)
    {
        IFFResList *list = GetResList(type, false);
        if (list == end())
            return 0;
        if (callback)
            list->mCallback = callback;
        for (IFFResNode *node = list->begin(); node != list->end(); ++node) {
            if (node->mName.compareNoCase(name) == 0 && GetLanguage(node->mFlags) == 0)
                return node;
        }
        return 0;
    }

    IFFResNode *GetIndNode(u32 type, int index, ResCallback callback)
    {
        IFFResList *list = GetResList(type, false);
        if (list == end())
            return 0;
        if (callback)
            list->mCallback = callback;
        if (index >= 1 && index <= list->size())
            return list->begin() + index - 1;
        return 0;
    }

    s16 GetHighestID(u32 type, s16 highest)
    {
        IFFResList *list = GetResList(type, false);
        if (list != end()) {
            for (IFFResNode *node = list->begin(); node != list->end(); ++node) {
                if (node->mID > highest)
                    highest = node->mID;
            }
        }
        return highest;
    }
};

// Wii: IFFResFile2, an IFF resource file held in memory: a 0x40-byte header, then blocks that
// each start with an IFFHeader. MemFile is its second base, with its own vtable (0x4BB7C0) at
// +0x134. The errors are MemFile's, and -98 and -99 for a resource that is not there, -95 for
// what the class does not do, -100 for a type that is not there.
class IFFResFile2 : public iResFile, public MemFile {
public:
    IFFResMap *mMap;     // 0x138  Wii 0x430
    int mFreeStart;      // 0x13c  NewBlockHeader starts its search here; name ours
    int mMapOffset;      // 0x140  the 'rsmp' block, named in the file's header; name ours
    int mBlocksChanged;  // 0x144  Close writes the map again when set; name ours
    int field_0x148;     // 0x148
    StackString<260> *mReopenName; // 0x14c  between CloseForReopen and Reopen; name ours

    IFFResFile2();                                                 // 0x24C5A0
    virtual ~IFFResFile2();                                        // 0x24C608
    virtual int Create(const StringBuffer &name);                  // 0x24C678
    virtual int Delete(const StringBuffer &name);                  // 0x24C828
    virtual int Open(const StringBuffer &name);                    // 0x1F5960
    virtual int CloseForReopen();                                  // 0x24C888
    virtual int Reopen();                                          // 0x24C8F0
    virtual int Close();                                           // 0x1F5DF0
    virtual void Update();                                         // 0x1F6320
    virtual int Writable();                                        // 0x24C978
    virtual void GetFileName(StringBuffer &name);                  // 0x24C980
    virtual int ValidFile();                                       // 0x24C9A0
    virtual s16 CountTypes();                                      // 0x24C9C0
    virtual int GetIndType(s16 index);                             // 0x24CA48
    virtual s16 Count(int type);                                   // 0x24CB20
    virtual Memory::HandleNode *GetByID(int type, s16 id, ResCallback callback); // 0x24CBE0
    virtual Memory::HandleNode *GetByName(int type, const StringBuffer &name, ResCallback callback); // 0x1F66F8
    virtual Memory::HandleNode *GetByIndex(int type, s16 index, ResCallback callback); // 0x1F6878
    virtual Memory::HandleNode *GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback); // 0x1F6540
    virtual void GetName(Memory::HandleNode *node, StringBuffer &name); // 0x24CC18
    virtual int GetResType(Memory::HandleNode *node);              // 0x1F6AD8
    virtual void GetID(Memory::HandleNode *node, s16 *id);         // 0x24CD28
    virtual void GetIndex(Memory::HandleNode *node, s16 *index);   // 0x24CE28
    virtual char GetLanguage(Memory::HandleNode *node);            // 0x1F69D8
    virtual void FindUniqueName(int type, StringBuffer &name);     // 0x1F6BD0
    virtual int FindUniqueID(int type);                            // 0x24CEA8
    virtual void Detach(Memory::HandleNode *node);                 // 0x1F6D50
    virtual void Load(Memory::HandleNode *node);                   // 0x24CF80
    virtual bool IsLittleEndian(Memory::HandleNode *node);         // 0x1F6E90
    virtual void SetID(Memory::HandleNode *node, s16 id);          // 0x24CFF0
    virtual void Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool littleEndian); // 0x24D0A0
    virtual void AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, char language, bool littleEndian); // 0x1F6FA8
    virtual void Write(Memory::HandleNode *node);                  // 0x1F7200
    virtual void Remove(Memory::HandleNode *node);                 // 0x1F7498
    virtual void SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language); // 0x1F75F8

    int WriteHeader(MemFile *file, int mapOffset);                 // 0x24C720
    inline int MoveBlock(int offset, int by, int size, u8 *buffer); // IFFResFile2.cpp
    int Defrag();                                                  // 0x1F7E60  Wii's name
    int LowLevelRemove(IFFResNode *node);                          // 0x24D0D8
    int InvalBlockHeader(int offset);                              // 0x24D168
    int GetBlockHeader(IFFHeader *header, int offset);             // 0x24D1E8
    // The same, inline (IFFBehResFile::IFFNodeSize). The body is after the class.
    inline int GetBlockHeaderInline(IFFHeader *header, int offset);
    int SetBlockHeader(IFFHeader *header, int offset);             // 0x1F7CA8
    int LoadNode(IFFResNode *node, ResCallback callback, int type); // 0x1F77D8
    // Finds room for size bytes and writes a free block's header there.
    int NewBlockHeader(IFFHeader *header, u32 size, int *offset);  // 0x1F7998

    // The start of most functions: -49 is recorded as the error unless a file is open.
    int CheckOpen()
    {
        if (!ValidFile())
            SetError(-49);
        else
            SetError(0);
        return GetError();
    }
    inline int WriteHeaderInline(MemFile *file, int mapOffset);    // IFFResFile2.cpp
};

// Reads a block's header and turns it to the machine's byte order.
inline int IFFResFile2::GetBlockHeaderInline(IFFHeader *header, int offset)
{
    int size = sizeof(IFFHeader);
    int error = SetPos(offset);
    if (error)
        return error;
    error = ReadBlock(header, &size);
    if (error)
        return error;
    Swizzle4(&header->mType);
    Swizzle4(&header->mSize);
    Swizzle2(&header->mID);
    Swizzle2(&header->mFlags);
    return 0;
}

// Wii: IFFBehResFile, the IFF file the behaviors (BHAV trees) are read from.
class IFFBehResFile : public IFFResFile2 {
public:
    virtual int Open(const StringBuffer &name);      // 0x1F80C0
    int IFFNodeSize(u16 count, u32 type);            // 0x1F8638
    void RefreshBufferWithBehavior();                // 0x1F8790  Wii's name
};
#endif
