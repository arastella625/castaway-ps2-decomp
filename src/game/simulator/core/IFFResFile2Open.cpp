#include "game/simulator/core/IFFResFile2.h"

#include "game/simulator/core2/ReconObject.h"

// Reads the map of the file's blocks, or makes one by walking them when the file has none (a
// version 2.0 file) or its map isn't usable. Behaviors and the texts beside them are left out.
int IFFResFile2::Open(const StringBuffer &name)
{
    IFFHeader header;
    if (ValidFile())
        return -47;
    int mapOffset = 0;
    int error;
    // The game's code shows a loop that runs once here, perhaps from a macro.
    do {
        error = MemFile::Open(name);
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
            if (GetBlockHeader(&header, mapOffset) == 0 && !(header.mFlags & 4) && header.mType == 'rsmp') {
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
        while (GetBlockHeader(&header, offset) == 0) {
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

    mMap->RemoveAllNodesOfType('BHAV');
    mMap->RemoveAllNodesOfType('TREE');
    mMap->RemoveAllNodesOfType('POSI');
    mMap->RemoveAllNodesOfType('TPRP');
    mMap->RemoveAllNodesOfType('rsmp');
    mBlocksChanged = 0;
    return 0;
}
