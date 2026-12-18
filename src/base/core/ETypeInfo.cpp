#include "game/level/EStorable.h"
#include "game/cas/CasUtils.h"

// Fills a class's record and adds it to the tree. A class that names itself as its base has none.
ETypeInfo *ETypeInfo::Register(EStorable *(*create)(), void (*construct)(void *), void (*destruct)(void *),
                               u16 version, const char *name, ETypeInfo *base)
{
    mNew = create;
    mConstruct = construct;
    mDestruct = destruct;
    mName = name;
    mKey = EChecksum::Compute(name);
    mVersion = version;
    mNoName = 0xFFFF;
    mBase = base != this ? base : 0;
    m_count++;
    Insert();
    return this;
}

// BUG: a second class with the same key goes on the list but not in the tree, and its two links
// are left unset.
void ETypeInfo::Insert()
{
    mNextType = m_first;
    m_first = this;
    ETypeInfo *node = m_root;
    ETypeInfo *parent = 0;
    while (node) {
        if (node->mKey == mKey)
            return;
        parent = node;
        if (mKey < node->mKey)
            node = parent->mLeft;
        else
            node = parent->mRight;
    }
    if (parent) {
        if (mKey < parent->mKey)
            parent->mLeft = this;
        else
            parent->mRight = this;
    } else {
        m_root = this;
    }
    mLeft = mRight = 0;
}

ETypeInfo *ETypeInfo::Find(u32 key)
{
    ETypeInfo *node = m_root;
    while (node) {
        if (key < node->mKey)
            node = node->mLeft;
        else if (key > node->mKey)
            node = node->mRight;
        else
            break;
    }
    return node;
}

// A class counts as derived from itself.
bool ETypeInfo::IsDerivedFrom(const ETypeInfo *type) const
{
    const ETypeInfo *node = this;
    do {
        if (node == type)
            return true;
        node = node->mBase;
    } while (node);
    return false;
}
