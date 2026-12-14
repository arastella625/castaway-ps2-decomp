#ifndef COMMON_EASTLTREETYPES_H
#define COMMON_EASTLTREETYPES_H

#include "common/EASTLTree.h"
#include "common/types.h"

class Room;
class FTilePt;
class cHitControlGroup;
class cTrack;
class ERSoundEvent;

// Stand-ins for the key and value types, as far as the node's copy shows them.
// The real CTilePt is game/simulator/core/CTilePt.h, but there every member is inline, and the
// game's tree copies call 0x248AD0, 0x248AF0, 0x248BE0 and 0x248C80 out of line. Never include
// both headers in one file.
class CTilePt {
public:
    s8 mX, mY, mLevel;

    ~CTilePt();                                // 0x248BE0
    CTilePt(const CTilePt &other);             // 0x248AD0
    CTilePt(const FTilePt &pt, int level);     // 0x248AF0
    bool operator<(const CTilePt &other) const; // 0x248C80
};
struct DiagonalNode {
    int field_0x0, field_0x4;
};
class NamespaceSelector {
public:
    u32 field_0x0[0x13];

    ~NamespaceSelector();                              // 0x200DF0
    NamespaceSelector(const NamespaceSelector &other); // 0x245B50
};
class iResFile;
class ResFile;
struct FileRec {
    int field_0x0, field_0x4;
};
class ERModel;
struct model_dat {
    int field_0x0, field_0x4, field_0x8;
};
typedef eastl::pair<DiagonalNode, DiagonalNode> DiagonalPair;
typedef const ResFile *ResFilePtr;

typedef eastl::fixed_node_pool<24, 400, 4, 0, 0> ShortBoolPool;

// The map's tree type.
#define TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)                                               \
    eastl::rbtree<KEY, eastl::pair<KEY const, T>, eastl::COMPARE<KEY>, ALLOCATOR,              \
                  eastl::use_first<eastl::pair<KEY const, T> >, true, UNIQUE>

// The map's iterators.
#define Pair(KEY, T) eastl::pair<KEY const, T>
#define Iterator(KEY, T) eastl::rbtree_iterator<Pair(KEY, T), Pair(KEY, T) *, Pair(KEY, T) &>
#define ConstIterator(KEY, T) eastl::rbtree_iterator<Pair(KEY, T), Pair(KEY, T) const *, Pair(KEY, T) const &>

#endif
