#ifndef GAME_ECHEATS_H
#define GAME_ECHEATS_H

#include "common/types.h"
#include "common/eastl.h"
#include "game/cas/CasUtils.h"

class EGlobal;
class EFile;
class ECheatDMI;

// What a cheat's value is, by how ReadCheatsFile stores it. Names ours.
enum CheatType {
    kCheatVersion = 1, // text, compared with the game's own version first
    kCheatBool = 2,
    kCheatByte = 3,
    kCheatSignedByte = 4,
    kCheatSignedByte2 = 5, // read as 4, but the debug menu cannot change it
    kCheatShort = 6,
    kCheatText = 7,
    kCheatFloat = 8
};

// Wii: ECheatLookup, one cheat's entry in the lookup's hash chains. Field names ours; the
// constructor's arguments are the Wii's.
struct ECheatLookup {
    ECheatLookup *mNext;      // 0x00
    int mID;                  // 0x04
    char mName[0x40];         // 0x08
    const char *mDescription; // 0x48  empty when it is too long
    CheatType mType;          // 0x4c
    void *mValue;             // 0x50
    bool field_0x54;          // 0x54  the constructor's last argument
    bool field_0x58;          // 0x58
    ECheatDMI *mMenuItem;     // 0x5c  its line in the debug menu, from EnableCheats

    ECheatLookup(int id, const char *name, CheatType type, void *value, const char *description,
                 bool a, bool b); // 0x346800
    void WriteCheat(EFile *file, int &count); // 0x314740
    static u32 Hash(const char *name);     // 0x3468C0  EChecksum's of the name. Name ours
    bool IsNamed(const char *name) const;  // 0x3468E0  name ours
    // Wii's names; inlined on PS2.
    const char *GetName() const { return mName; }
    CheatType GetType() const { return mType; }
    void *GetVarPointer() { return mValue; }
    // Wii: destroy, inlined on PS2 (ECheats::EmptyLookupList); a plain delete there.
    void destroy() { delete this; }
};

// Wii: HashList<ECheatLookup, char *, 64>, the base of ECheats.
struct HashList {
    ECheatLookup *mBuckets[64]; // 0x000
};

// Wii: HashIterator<ECheatLookup, char *, 64>, a place in the lookup. Bucket 64 is the end.
struct HashIterator {
    HashList *mList;     // 0x0
    int mBucket;         // 0x4
    ECheatLookup *mNode; // 0x8

    HashIterator()
    {
        mBucket = 0;
        mNode = 0;
    }
    bool operator==(const HashIterator &other) const
    {
        return mBucket == other.mBucket && mNode == other.mNode && mList == other.mList;
    }
    bool operator!=(const HashIterator &other) const { return !(*this == other); }
    // Moves to the first entry in this bucket or a later one. Name ours.
    void FindNode()
    {
        for (; mBucket < 64; mBucket++) {
            if (mList->mBuckets[mBucket]) {
                mNode = mList->mBuckets[mBucket];
                break;
            }
        }
    }
    operator ECheatLookup *&() { return mNode; }
    HashIterator &operator++()
    {
        if (mNode) {
            ECheatLookup *next = mNode->mNext;
            mNode = next;
            if (!next)
                mBucket++;
        }
        if (!mNode)
            FindNode();
        return *this;
    }
};

// Wii: ECheats (game/unity), the debug cheat lookup EGlobal makes at +0x1CC. PS2 inlines
// HashList's members.
class ECheats : public HashList {
public:
    int field_0x100;            // 0x100  EmptyLookupList clears it
    int field_0x104;            // 0x104  a byte on Wii, a word on PS2
    int field_0x108;            // 0x108  Init clears it, Wii a byte at +0x105
    // Wii keeps the constructor and HashList's as functions; PS2 inlines both
    // (EGlobal::LoadPreGlobalRequirements).
    ECheats()
    {
        memset(mBuckets, 0, sizeof(mBuckets));
        EmptyLookupList();
        field_0x104 = 0;
    }
    ~ECheats(); // Wii: a function; inlined on PS2, in EGlobalReset.cpp
    // Wii: HashList::resetHash, inlined on PS2.
    void resetHash(int index)
    {
        ECheatLookup *lookup = mBuckets[index];
        if (lookup) {
            mBuckets[index] = 0;
            while (lookup) {
                ECheatLookup *next = lookup->mNext;
                lookup->destroy();
                lookup = next;
            }
        }
    }
    // Wii: HashList's, inlined on PS2.
    HashIterator find(const char *const &name)
    {
        int bucket = ECheatLookup::Hash(name) & 63;
        HashIterator it;
        it.mBucket = bucket;
        it.mList = this;
        ECheatLookup *node = mBuckets[bucket];
        while (node && !node->IsNamed(name))
            node = node->mNext;
        if (node)
            it.mNode = node;
        else
            it.mBucket = 64;
        return it;
    }
    HashIterator begin()
    {
        HashIterator it;
        it.mList = this;
        for (it.mBucket = 0; it.mBucket < 64; it.mBucket++) {
            if (it.mList->mBuckets[it.mBucket]) {
                it.mNode = it.mList->mBuckets[it.mBucket];
                break;
            }
        }
        return it;
    }
    HashIterator end()
    {
        HashIterator it;
        it.mList = this;
        it.mBucket = 64;
        return it;
    }
    void EmptyLookupList();             // 0x346770
    void ReadCheatsFile();              // 0x313DB8  Wii's name
    void WriteCheatsFile();             // 0x3467F0  Wii's name, empty here
    void EnableCheats();                // 0x314348  Wii's name
    void DisableCheats();               // 0x314558  Wii's name
    // Wii: HashList::addNode, inlined on PS2.
    void AddNode(ECheatLookup *lookup, u32 hash)
    {
        lookup->mNext = mBuckets[hash & 63];
        mBuckets[hash & 63] = lookup;
    }
    void Init(const EGlobal &globals);  // 0x3119A8
    void Update();                      // 0x3467F8, empty; name ours
};
STATIC_ASSERT(ECheats, sizeof(ECheats) == 0x10C);

#endif
