#include "game/simulator/core/IFFResFile2.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core2/ReconObject.h"

#include "common/StringFunctions.h"

const u32 kFreeBlock = 0x58585858; // 'XXXX'

IFFResFile2::IFFResFile2()
{
    mFreeStart = -1;
    mMap = 0;
    mMapOffset = 0;
    mBlocksChanged = 0;
    field_0x148 = 0;
    mReopenName = 0;
}

IFFResFile2::~IFFResFile2()
{
    if (ValidFile())
        Close();
}

int IFFResFile2::Create(const StringBuffer &name)
{
    if (ValidFile())
        return -47;
    int error = MemFile::Create(name);
    if (error)
        return error;
    MemFile file;
    file.Open(name);
    error = WriteHeader(&file, 0);
    file.Close();
    return error;
}

// Version 2.5. The map's old block is freed first.
inline int IFFResFile2::WriteHeaderInline(MemFile *file, int mapOffset)
{
    int oldOffset = mMapOffset;
    if (oldOffset) {
        mMapOffset = 0;
        int error = InvalBlockHeader(oldOffset);
        mMapOffset = oldOffset;
        if (error)
            return error;
    }
    char header[0x40];
    for (int i = 0; i < 0x40; i++)
        header[i] = kIFFFileHeader[i];
    header[9] = '2';
    header[11] = '5';
    header[0x3c] = mapOffset >> 24;
    header[0x3d] = mapOffset >> 16;
    header[0x3e] = mapOffset >> 8;
    header[0x3f] = mapOffset;
    int size = 0x40;
    int error = file->SetPos(0);
    if (error)
        return error;
    error = file->WriteBlock(header, &size);
    if (error)
        return error;
    Flush();
    mMapOffset = mapOffset;
    if (file == this)
        mBlocksChanged = 1;
    return 0;
}

int IFFResFile2::WriteHeader(MemFile *file, int mapOffset)
{
    return WriteHeaderInline(file, mapOffset);
}

int IFFResFile2::Delete(const StringBuffer &name)
{
    if (ValidFile())
        return -47;
    return MemFile::Delete(name);
}

int IFFResFile2::CloseForReopen()
{
    mReopenName = new StackString<260>;
    MemFile::GetFileName(*mReopenName);
    return Close();
}

int IFFResFile2::Reopen()
{
    StackString<260> name(*mReopenName);
    delete mReopenName;
    mReopenName = 0;
    if (name.length() == 0)
        return -50;
    int error = Open(name);
    mFreeStart = 0;
    return error;
}

int IFFResFile2::Writable()
{
    return mWritable;
}

void IFFResFile2::GetFileName(StringBuffer &name)
{
    MemFile::GetFileName(name);
}

int IFFResFile2::ValidFile()
{
    return MemFile::ValidFile();
}

s16 IFFResFile2::CountTypes()
{
    if (CheckOpen())
        return 0;
    return mMap->CountTypes();
}

int IFFResFile2::GetIndType(s16 index)
{
    if (CheckOpen())
        return 0;
    int type = mMap->GetIndexedType(index);
    if (!type)
        SetError(-100);
    return type;
}

s16 IFFResFile2::Count(int type)
{
    if (CheckOpen())
        return 0;
    return mMap->CountNodes(type);
}

Memory::HandleNode *IFFResFile2::GetByID(int type, s16 id, ResCallback callback)
{
    return GetByIDAndLanguage(type, id, 0, callback);
}

void IFFResFile2::GetName(Memory::HandleNode *handle, StringBuffer &name)
{
    if (!CheckOpen()) {
        u32 type;
        IFFResNode *node = mMap->GetNode(handle, &type, 0);
        if (node) {
            name.copy(node->mName);
        } else {
            name.erase();
            SetError(-98);
        }
    }
}

void IFFResFile2::GetID(Memory::HandleNode *handle, s16 *id)
{
    if (!CheckOpen()) {
        u32 type;
        IFFResNode *node = mMap->GetNode(handle, &type, 0);
        if (node)
            *id = node->mID;
        else
            SetError(-98);
    }
}

// Not supported.
void IFFResFile2::GetIndex(Memory::HandleNode *handle, s16 *index)
{
    if (!CheckOpen()) {
        SetError(-95);
        *index = 0;
    }
}

int IFFResFile2::FindUniqueID(int type)
{
    if (CheckOpen())
        return 0;
    return (s16)(mMap->GetHighestID(type, 128) + 1);
}

// Not supported: a lookup already loads what it finds.
void IFFResFile2::Load(Memory::HandleNode *handle)
{
    if (!CheckOpen())
        SetError(-95);
}

void IFFResFile2::SetID(Memory::HandleNode *handle, s16 id)
{
    StackString<64> name;
    GetName(handle, name);
    char language = GetLanguage(handle);
    if (field_0x4 == 0)
        SetInfo(handle, id, name, language);
}

void IFFResFile2::Add(Memory::HandleNode *handle, int type, s16 id, const StringBuffer &name, bool littleEndian)
{
    AddWithLanguage(handle, type, id, name, 0, littleEndian);
}

int IFFResFile2::LowLevelRemove(IFFResNode *node)
{
    if (node->mOffset != -1) {
        int error = InvalBlockHeader(node->mOffset);
        if (error)
            return error;
    }
    Memory::HFree(node->mNode);
    node->mNode = 0;
    return 0;
}

// Marks a block free.
int IFFResFile2::InvalBlockHeader(int offset)
{
    IFFHeader header;
    int error = GetBlockHeader(&header, offset);
    if (error)
        return error;
    header.mFlags |= 4;
    header.mType = kFreeBlock;
    mMap->AddToFragSize(header.mSize);
    return SetBlockHeader(&header, offset);
}

int IFFResFile2::GetBlockHeader(IFFHeader *header, int offset)
{
    return GetBlockHeaderInline(header, offset);
}

// Writes the resources that have no block yet, the last ones first.
void IFFResFile2::Update()
{
    if (!CheckOpen()) {
        char unused[260]; // the game's frame has room for a buffer this size, never used
        int error = 0;
        IFFResMap *map = mMap;
        for (int i = map->CountTypes(); i >= 1; i--) {
            u32 type = map->GetIndexedType(i);
            for (int j = map->CountNodes(type); j >= 1; j--) {
                IFFResNode *node = map->GetIndNode(type, j, 0);
                if (node->mOffset == -1) {
                    Write(node->mNode);
                    if (!error)
                        error = GetError();
                }
            }
        }
        if (!error)
            error = Flush();
        SetError(error);
    }
}

Memory::HandleNode *IFFResFile2::GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback)
{
    if (CheckOpen())
        return 0;
    IFFResNode *node = mMap->GetNodeWithLanguage(type, id, language, callback);
    if (!node) {
        if (!ValidFile())
            SetError(-49);
        else
            SetError(-98);
        return 0;
    }
    SetError(LoadNode(node, callback, type));
    return node->mNode;
}

Memory::HandleNode *IFFResFile2::GetByName(int type, const StringBuffer &name, ResCallback callback)
{
    if (CheckOpen())
        return 0;
    if (name.length() == 0) {
        SetError(-99);
        return 0;
    }
    IFFResNode *node = mMap->GetNode(type, StackString<64>(name), callback);
    if (node) {
        SetError(LoadNode(node, callback, type));
        return node->mNode;
    }
    SetError(-99);
    return 0;
}

Memory::HandleNode *IFFResFile2::GetByIndex(int type, s16 index, ResCallback callback)
{
    if (CheckOpen())
        return 0;
    IFFResNode *node = mMap->GetIndNode(type, index, callback);
    if (!node) {
        if (!ValidFile())
            SetError(-49);
        else
            SetError(-98);
        return 0;
    }
    SetError(LoadNode(node, callback, type));
    return node->mNode;
}

char IFFResFile2::GetLanguage(Memory::HandleNode *handle)
{
    if (CheckOpen())
        return 0;
    u32 type;
    IFFResNode *node = mMap->GetNode(handle, &type, 0);
    if (node)
        return ::GetLanguage(node->mFlags);
    SetError(-98);
    return 0;
}

int IFFResFile2::GetResType(Memory::HandleNode *handle)
{
    if (CheckOpen())
        return 0;
    u32 type;
    if (!mMap->GetNode(handle, &type, 0)) {
        SetError(-98);
        return 0;
    }
    return type;
}

// Puts 0, 1, 2... after the name until no resource of the type has it.
void IFFResFile2::FindUniqueName(int type, StringBuffer &name)
{
    if (!CheckOpen()) {
        StackString<64> base;
        int number = 0;
        base.copy(name);
        int unique = 0;
        while (!unique) {
            unique = 1;
            if (mMap->GetNode(type, StackString<64>(name), 0)) {
                name.copy(base);
                unique = 0;
                name.appendNum(number);
                number++;
            }
        }
    }
}

// Lets go of the data without freeing it. A resource not written yet is written first.
void IFFResFile2::Detach(Memory::HandleNode *handle)
{
    if (!CheckOpen()) {
        u32 type;
        IFFResNode *node = mMap->GetNode(handle, &type, 0);
        if (node) {
            if (node->mOffset == -1)
                Write(handle);
            node->mNode = 0;
            node->mFlags = node->mFileFlags;
            SetError(0);
        } else {
            SetError(-99);
        }
    }
}

bool IFFResFile2::IsLittleEndian(Memory::HandleNode *handle)
{
    if (CheckOpen())
        return true;
    u32 type;
    IFFResNode *node = mMap->GetNode(handle, &type, 0);
    if (node) {
        SetError(0);
        return ::IsLittleEndian(node->mFlags);
    }
    SetError(-99);
    return true;
}

// Replaces the resource with the same type, number and language. The data goes to the file with
// Write or Update.
void IFFResFile2::AddWithLanguage(Memory::HandleNode *handle, int type, s16 id, const StringBuffer &name, char language, bool littleEndian)
{
    if (!CheckOpen()) {
        if (!ValidFile()) {
            SetError(-49);
            return;
        }
        if (!Writable()) {
            SetError(-45);
            return;
        }
        IFFResNode *node = mMap->GetNodeWithLanguage(type, id, language, 0);
        if (node) {
            if (node->mNode == handle)
                node->mNode = 0;
            int error = LowLevelRemove(node);
            if (error) {
                SetError(error);
                return;
            }
            Flush();
        } else {
            node = mMap->MakeNewNode(type);
        }
        node->mID = id;
        if (littleEndian)
            node->mFlags = 0x10;
        else
            node->mFlags = 0;
        node->SetLanguage(language);
        node->mFileFlags = 0;
        node->mNode = handle;
        node->mName.copy(name);
        node->mOffset = -1;
    }
}

// A resource that kept its size goes back to its block; otherwise that block is freed.
void IFFResFile2::Write(Memory::HandleNode *handle)
{
    if (!CheckOpen()) {
        if (!ValidFile()) {
            SetError(-49);
            return;
        }
        if (!Writable()) {
            SetError(-45);
            return;
        }
        u32 type;
        IFFResNode *node = mMap->GetNode(handle, &type, 0);
        if (!node) {
            SetError(-99);
            return;
        }
        SetError(0);
        int size = Memory::HGetSize(handle);
        IFFHeader header;
        if (node->mOffset != -1) {
            GetBlockHeader(&header, node->mOffset);
            if (header.mSize != size + (int)sizeof(IFFHeader)) {
                InvalBlockHeader(node->mOffset);
                NewBlockHeader(&header, size, &node->mOffset);
            }
        } else {
            NewBlockHeader(&header, size, &node->mOffset);
        }
        header.mType = type;
        header.mID = node->mID;
        header.mFlags = node->mFlags;
        node->mName.length();
        strncpy(header.mName, node->mName.c_str(), 63);
        header.mName[63] = 0;
        int error = SetBlockHeader(&header, node->mOffset);
        if (!error) {
            error = SetPos(node->mOffset + sizeof(IFFHeader));
            if (!error)
                error = WriteBlock(handle->mData, &size);
        }
        if (error) {
            SetError(error);
            return;
        }
        node->mFileFlags = node->mFlags;
        Flush();
    }
}

void IFFResFile2::Remove(Memory::HandleNode *handle)
{
    if (!CheckOpen()) {
        if (!Writable()) {
            SetError(-45);
            return;
        }
        u32 type;
        IFFResNode *node = mMap->GetNode(handle, &type, 0);
        if (node) {
            int error = LowLevelRemove(node);
            if (error)
                SetError(error);
            else
                mMap->RemoveNode(node);
        } else {
            SetError(-99);
        }
        Flush();
    }
}

// The language is not used.
void IFFResFile2::SetInfo(Memory::HandleNode *handle, s16 id, const StringBuffer &name, char language)
{
    if (!CheckOpen()) {
        u32 type;
        IFFResNode *node = mMap->GetNode(handle, &type, 0);
        if (node) {
            int changed = 0;
            if (node->mID != id) {
                node->mID = id;
                changed = 1;
            }
            if (name.compare(node->mName)) {
                node->mName.copy(name);
                changed = 1;
            }
            if (changed && node->mOffset != -1) {
                IFFHeader header;
                int error = GetBlockHeader(&header, node->mOffset);
                if (!error) {
                    header.mID = node->mID;
                    node->mName.length();
                    strncpy(header.mName, node->mName.c_str(), 63);
                    header.mName[63] = 0;
                    SetBlockHeader(&header, node->mOffset);
                }
                SetError(error);
            }
        } else {
            SetError(-99);
        }
        Flush();
    }
}

// Reads a resource the first time it is asked for. Data the file keeps big-endian goes through
// the callback, which swaps it.
int IFFResFile2::LoadNode(IFFResNode *node, ResCallback callback, int type)
{
    if (!node->mNode) {
        IFFHeader header;
        int error = GetBlockHeader(&header, node->mOffset);
        if (error)
            return error;
        int size = header.mSize - sizeof(IFFHeader);
        if ((u32)size > 0x40000000)
            return -1;
        if ((int)header.mType != type)
            return -1;
        node->mNode = Memory::HAlloc(size);
        if (node->mNode) {
            error = SetPos(node->mOffset + sizeof(IFFHeader));
            if (error)
                return error;
            void *data = node->mNode->mData;
            if (data) {
                error = ReadBlock(data, &size);
                if (error) {
                    Memory::HFree(node->mNode);
                    node->mNode = 0;
                    return error;
                }
                if (!((node->mFileFlags >> 4) & 1) && callback) {
                    callback(data, size);
                    node->mFlags |= 0x10;
                }
            }
        }
    }
    return 0;
}

// The file's header loses its map first: the map no longer fits the blocks.
int IFFResFile2::SetBlockHeader(IFFHeader *header, int offset)
{
    int error;
    mBlocksChanged = 1;
    if (mMapOffset) {
        error = WriteHeaderInline(this, 0);
        if (error)
            return error;
    }
    error = SetPos(offset);
    if (error)
        return error;
    int size = sizeof(IFFHeader);
    Swizzle4(&header->mType);
    Swizzle4(&header->mSize);
    Swizzle2(&header->mID);
    Swizzle2(&header->mFlags);
    error = WriteBlock(header, &size);
    Swizzle4(&header->mType);
    Swizzle4(&header->mSize);
    Swizzle2(&header->mID);
    Swizzle2(&header->mFlags);
    return error;
}

// Wii's name, inlined on PS2: moves a block of the file back by some bytes, through the buffer.
inline int IFFResFile2::MoveBlock(int offset, int by, int size, u8 *buffer)
{
    if (by) {
    int from = offset;
    int to = offset - by;
    int left = size;
    while (left > 0) {
        int chunk = 0xc800;
        if (left < chunk)
            chunk = left;
        int error = SetPos(from);
        if (error)
            return error;
        error = ReadBlock(buffer, &chunk);
        if (error)
            return error;
        error = SetPos(to);
        if (error)
            return error;
        error = WriteBlock(buffer, &chunk);
        if (error)
            return error;
        from += chunk;
        to += chunk;
        left -= chunk;
    }
    }
    return 0;
}

// Wii's name. The free blocks and the old map go, and the blocks after them move up.
int IFFResFile2::Defrag()
{
    u8 *buffer = new u8[0xc800];
    if (!buffer)
        return -200;
    IFFHeader header;
    int offset = 0x40;
    int freed = 0;
    while (GetBlockHeaderInline(&header, offset) == 0) {
        if (header.mFlags & 4) {
            freed += header.mSize;
        } else if (header.mType == 'rsmp') {
            freed += header.mSize;
        } else {
            int error = MoveBlock(offset, freed, header.mSize, buffer);
            if (error)
                return error;
            error = mMap->UpdateOffset(offset, freed);
        }
        offset += header.mSize;
    }
    delete[] buffer;
    SetFileSize(offset - freed);
    mFreeStart = -1;
    mMap->SetFragSize(0);
    return 0;
}

// 0x24C540
void IFFResMap::DoStream(ReconBuffer *buffer, int version)
{
    buffer->Recon32(&mFragSize, 1);
    DoContainerStream(mLists, begin(), buffer, version);
}

// Writes the map again when something changed, or packs the file first when it has 10 KB or
// more of free blocks and no map.
int IFFResFile2::Close()
{
    if (CheckOpen())
        return GetError();
    int error = 0;
    if (Writable() && mBlocksChanged) {
        Update();
        error = field_0x4;
    }
    if (!error && Writable() && !mMapOffset && mBlocksChanged && !field_0x148
        && mMap->GetFragSize() >= 0x2800)
        error = Defrag();
    if (Writable() && !error && mBlocksChanged) {
        mMap->RemoveAllNodesOfType('rsmp');
        if (!mMap->GetNode('rsmp', 0, 0)) {
            Memory::HandleNode *data = ReconSaveObject(mMap, 'rsmp', 0);
            if (data) {
                StackString<64> name("");
                Add(data, 'rsmp', 0, name, true);
                if (!field_0x4) {
                    Write(data);
                    if (!field_0x4) {
                        IFFResNode *node = mMap->GetNode('rsmp', 0, 0);
                        if (node && node->mOffset != -1)
                            WriteHeaderInline(this, node->mOffset);
                    }
                }
            }
        }
    }
    mMap->FreeAllHandles();
    mMap->RemoveAllNodes();
    delete mMap;
    mMap = 0;
    error = MemFile::Close();
    SetError(error);
    return error;
}

// Free blocks next to each other are joined on the way. A larger block than needed is split, if
// what is left has room for a header.
int IFFResFile2::NewBlockHeader(IFFHeader *header, u32 size, int *offset)
{
    int error;
    mBlocksChanged = 1;
    if (mMapOffset) {
        error = WriteHeaderInline(this, 0);
        if (error)
            return error;
    }
    IFFHeader next;
    int total = size + sizeof(IFFHeader);
    if (mFreeStart > 0)
        *offset = mFreeStart;
    else
        *offset = 0x40;
    while (GetBlockHeader(header, *offset) == 0) {
        mFreeStart = *offset;
        if (header->mFlags & 4) {
            int joined = 0;
            while (GetBlockHeader(&next, *offset + header->mSize) == 0 && (next.mFlags & 4)) {
                joined = 1;
                header->mSize += next.mSize;
            }
            if (joined) {
                error = SetBlockHeader(header, *offset);
                if (error)
                    return error;
            }
            if (header->mSize == total) {
                mMap->AddToFragSize(-total);
                return 0;
            }
            if (header->mSize >= total + (int)sizeof(IFFHeader)) {
                next.mType = kFreeBlock;
                next.mSize = header->mSize - total;
                next.mFlags = 4;
                error = SetBlockHeader(&next, *offset + total);
                if (error)
                    return error;
                header->mSize = total;
                error = SetBlockHeader(header, *offset);
                if (error)
                    return error;
                mMap->AddToFragSize(-total);
                return 0;
            }
        }
        *offset += header->mSize;
    }
    int fileSize;
    error = GetFileSize(&fileSize);
    if (error)
        return error;
    mFreeStart = *offset;
    header->mType = kFreeBlock;
    header->mSize = total;
    header->mFlags = 4;
    header->SetName(StackString<64>((const char *)0));
    return SetBlockHeader(header, *offset);
}
