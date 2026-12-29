#ifndef GAME_ECHEATS_H
#define GAME_ECHEATS_H

#include "common/types.h"
#include "common/eastl.h"

class EGlobal;

// Wii: ECheatLookup, one cheat's entry in the lookup's hash chains.
struct ECheatLookup {
    // The variable's type; names ours, from how ECheatDMI reads it.
    enum Type { TYPE_BOOL = 2, TYPE_U8 = 3, TYPE_S8 = 4, TYPE_S8_2 = 5, TYPE_S16 = 6, TYPE_FLOAT = 8 };

    ECheatLookup *mNext; // 0x00
    u32 pad_0x4;
    char mName[0x44];    // 0x08
    int mType;           // 0x4c
    void *mVarPointer;   // 0x50
    // Wii's names; inlined on PS2.
    const char *GetName() const { return mName; }
    int GetType() const { return mType; }
    void *GetVarPointer() { return mVarPointer; }
    // Wii: destroy, inlined on PS2 (ECheats::EmptyLookupList); a plain delete there.
    void destroy() { delete this; }
};

// Wii: ECheats (game/unity), the debug cheat lookup EGlobal makes at +0x1CC. The first 0x100
// bytes are Wii's HashList<ECheatLookup, char *, 64>, whose members PS2 inlines.
class ECheats {
public:
    ECheatLookup *mBuckets[64]; // 0x000
    int field_0x100;            // 0x100  EmptyLookupList clears it
    int field_0x104;            // 0x104  a byte on Wii, a word on PS2
    u32 pad_0x108;
    // Wii keeps the constructor and HashList's as functions; PS2 inlines both
    // (EGlobal::LoadPreGlobalRequirements).
    ECheats()
    {
        memset(mBuckets, 0, sizeof(mBuckets));
        EmptyLookupList();
        field_0x104 = 0;
    }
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
    void EmptyLookupList();             // 0x346770
    void Init(const EGlobal &globals);  // 0x3119A8
};
STATIC_ASSERT(ECheats, sizeof(ECheats) == 0x10C);

#endif
