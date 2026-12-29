#include "game/simulator/core/IFFResFile2.h"

namespace eastl {
inline IFFResNode *vector<IFFResNode, allocator>::erase(IFFResNode *position)
{
    return erase_by_copy(*this, position);
}
inline IFFResList *vector<IFFResList, allocator>::erase(IFFResList *position)
{
    return erase_by_copy(*this, position);
}
}

IFFResList::IFFResList(const IFFResList &other)
    : mNodes(other.mNodes), mType(other.mType), mCallback(other.mCallback)
{
}

IFFResList *IFFResMap::GetResList(u32 type, bool create)
{
    IFFResList *list;
    for (list = begin(); list != end(); ++list) {
        if (list->mType == type)
            break;
    }
    if (create && list == end()) {
        mLists.push_back(IFFResList(type));
        list = begin() + mLists.size() - 1;
    }
    return list;
}

IFFResNode *IFFResMap::MakeNewNode(u32 type)
{
    IFFResList *list = GetResList(type, true);
    list->mNodes.push_back(IFFResNode());
    return list->begin() + list->mNodes.size() - 1;
}

// A list that loses its last node goes too.
void IFFResMap::RemoveNode(IFFResNode *node)
{
    for (IFFResList *list = begin(); list != end(); ++list) {
        for (IFFResNode *i = list->begin(); i != list->end(); ++i) {
            if (i == node) {
                list->mNodes.erase(i);
                if (list->size() == 0)
                    mLists.erase(list);
                return;
            }
        }
    }
}

void IFFResMap::RemoveAllNodes()
{
    mLists.clear();
}

void IFFResMap::RemoveAllNodesOfType(u32 type)
{
    IFFResList *list = GetResList(type, false);
    if (list != end())
        mLists.erase(list);
}
