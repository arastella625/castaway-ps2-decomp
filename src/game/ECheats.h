#ifndef GAME_ECHEATS_H
#define GAME_ECHEATS_H

#include "common/types.h"
#include "common/eastl.h"

class EGlobal;
class EFile;

enum CheatType { };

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
    int field_0x5c;           // 0x5c

    ECheatLookup(int id, const char *name, CheatType type, void *value, const char *description,
                 bool a, bool b); // 0x346800
    void WriteCheat(EFile *file, int &count); // 0x314740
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
