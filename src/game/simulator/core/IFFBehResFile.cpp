#include "game/simulator/core/IFFResFile2.h"

#include "game/simulator/core2/ReconObject.h"

// Wii: IFFNodeSize. The bytes of the first count resources of one type, headers included.
int IFFBehResFile::IFFNodeSize(u16 count, u32 type)
{
    int total = 0;
    for (u16 i = 1; i <= count; i++) {
        IFFResNode *node = mMap->GetIndNode(type, i, 0);
        if (node) {
            IFFHeader header;
            if (GetBlockHeaderInline(&header, node->mOffset) == 0)
                total += header.mSize;
        }
    }
    return total;
}

// IFFResFile2's, but it keeps the behaviors. When the name given doesn't open, the same name
// with .xml added is tried.
int IFFBehResFile::Open(const StringBuffer &name)
{
    IFFHeader header;
    if (ValidFile())
        return -47;
    int opened = 0;
    int mapOffset = 0;
    int error;
    // The game's code shows a loop that runs once here, perhaps from a macro.
    do {
        StackString<260> other;
        StackString<12> extension;
        ExtractExtension(name, other, extension);
        other.append(".xml", -1);
        error = MemFile::Open(name);
        if (error)
            error = MemFile::Open(other);
        else
            opened = 1;
        if (!error) {
            int size = 0x40;
            u8 fileHeader[0x40];
            error = SetPos(0);
            if (!error)
                error = ReadBlock(fileHeader, &size);
            if (!error) {
                for (int i = 0; i < 0x40; i++) {
                    if (kIFFFileHeader[i] != '*' && kIFFFileHeader[i] != fileHeader[i]) {
                        error = -93;
                        break;
                    }
                }
                if (!error) {
                    s16 version = ((fileHeader[9] - '0') << 8) | (fileHeader[11] - '0');
                    if (version != 0x200) {
                        if (version == 0x205) {
                            mapOffset = fileHeader[0x3c] << 24;
                            mapOffset |= fileHeader[0x3d] << 16;
                            mapOffset |= fileHeader[0x3e] << 8;
                            mapOffset |= fileHeader[0x3f];
                            mMapOffset = mapOffset;
                        } else {
                            error = -93;
                        }
                    }
                }
            }
            if (error)
                MemFile::Close();
            if (error)
                return error;
        }
    } while (0);
    if (!error) {
        mMap = new IFFResMap;
        if (mapOffset) {
            if (GetBlockHeaderInline(&header, mapOffset) == 0 && !(header.mFlags & 4) && header.mType == 'rsmp') {
                IFFResNode *node = mMap->MakeNewNode('rsmp');
                node->mID = header.mID;
                node->mFlags = header.mFlags;
                node->mOffset = mapOffset;
                node->mName = StackString<64>(header.mName);
                node->mNode = 0;
                int loadError = LoadNode(node, 0, header.mType);
                Memory::HandleNode *data = node->mNode;
                if (!loadError && data) {
                    node->mNode = 0;
                    ReconLoadObject(mMap, data, 'rsmp', 0);
                    Memory::HFree(data);
                    node = mMap->GetNode('rsmp', 0, 0);
                    if (node) {
                        mMap->RemoveAllNodes();
                        mapOffset = 0;
                    }
                } else {
                    mapOffset = 0;
                }
            } else {
                mapOffset = 0;
                error = -47;
            }
        }
    }
    if (error)
        return error;

    if (!mapOffset) {
        int offset = 0x40;
        while (GetBlockHeaderInline(&header, offset) == 0) {
            if (header.mSize < (int)sizeof(IFFHeader) || header.mSize > 0x40000000)
                break;
            if (header.mFlags & 4) {
                mMap->AddToFragSize(header.mSize);
            } else {
                IFFResNode *node = mMap->MakeNewNode(header.mType);
                if (node) {
                    node->mID = header.mID;
                    node->mFlags = header.mFlags;
                    node->mFileFlags = header.mFlags;
                    node->mOffset = offset;
                    node->mName = StackString<64>(header.mName);
                    node->mNode = 0;
                }
            }
            offset += header.mSize;
        }
    }

    if (Writable() && !opened)
        RefreshBufferWithBehavior();
    mMap->RemoveAllNodesOfType('rsmp');
    mBlocksChanged = 0;
    return 0;
}

// Wii: RefreshBufferWithBehavior. The file in memory is written again with only the behaviors and
// what goes with them, and then closed. It is opened again under its name with .xml.
void IFFBehResFile::RefreshBufferWithBehavior()
{
    u32 types[4] = {'BHAV', 'TREE', 'POSI', 'TPRP'};
    int count = mMap->CountTypes();
    eastl::vector<u32, eastl::allocator> others(eastl::allocator(0));
    for (int i = 1; i <= count; i++) {
        u32 type = mMap->GetIndexedType(i);
        bool found = false;
        for (int j = 0; j < 4; j++) {
            if (type == types[j]) {
                found = true;
                break;
            }
        }
        if (!found)
            others.push_back(type);
    }
    for (u32 *it = others.begin(); it != others.end(); ++it)
        mMap->RemoveAllNodesOfType(*it);
    others.clear();

    int size = 0;
    for (int i = 0; i < 4; i++) {
        u32 type = types[i];
        size += IFFNodeSize(mMap->CountNodes(type), type);
    }
    int error = SetPos(0x40);
    // A void pointer: with a known alignment the compiler would copy the headers in place.
    void *buffer = MainHeap()->MallocAlignedWrapper(size + 0x40, 0x40, 0, 0);

    u8 fileHeader[0x40];
    for (int i = 0; i < 0x40; i++)
        fileHeader[i] = kIFFFileHeader[i];
    fileHeader[9] = '2';
    fileHeader[11] = '5';
    fileHeader[0x3c] = 0;
    fileHeader[0x3d] = 0;
    fileHeader[0x3e] = 0;
    fileHeader[0x3f] = 0;
    memcpy(buffer, fileHeader, 0x40);

    int offset = 0x40;
    IFFHeader header;
    for (int i = 0; i < 4; i++) {
        u32 type = types[i];
        int nodes = mMap->CountNodes(type);
        for (u16 j = 1; j <= nodes; j++) {
            IFFResNode *node = mMap->GetIndNode(type, j, 0);
            if (node) {
                error = LoadNode(node, 0, type);
                if (!error && node->mNode) {
                    error = GetBlockHeaderInline(&header, node->mOffset);
                    if (!error) {
                        header.Swizzle();
                        memcpy((void *)((u32)buffer + offset), &header, sizeof(IFFHeader));
                        node->mOffset = offset;
                        offset += sizeof(IFFHeader);
                        memcpy((void *)((u32)buffer + offset), node->mNode->mData, node->mNode->mSize);
                        offset += node->mNode->mSize;
                    }
                }
            }
        }
    }
    error = SetFileSize(0);
    error = WriteBlock(buffer, &offset);
    MainHeap()->Free(buffer);

    StackString<260> name;
    StackString<260> other;
    StackString<12> extension;
    GetFileName(name);
    ExtractExtension(name, other, extension);
    other.append(".xml", -1);
    SetFileName(other);
    error = Flush();
    mMap->RemoveAllNodes();
    error = MemFile::Close();
    error = Open(other);
}
