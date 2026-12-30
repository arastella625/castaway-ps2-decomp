#ifndef GAME_SIMULATOR_CORE_EDITHVARIABLESET_H
#define GAME_SIMULATOR_CORE_EDITHVARIABLESET_H

#include "common/types.h"
#include "game/simulator/utility/ByteKeyMap.h"

// An object's named variables, scope 3 and 4 of an instruction. 0x30 bytes: the variables the
// object has as its own (a byte_key_map from variable number 0 to 71 to a short), the object's
// type, and a copy of eight variables the game reads often. A variable the object doesn't have
// is looked up in its type's shared map (GetCategoryVariableMap).
class cXObject;
class ReconBuffer;

class EdithVariableSet {
public:
    typedef simstd::byte_key_map<72, s16> VariableMap;
    // A map for each object type (18 of them) of the variables every object of the type shares.
    typedef simstd::byte_key_map<18, VariableMap> CategoryMap;

    VariableMap mMap; // 0x00
    u8 mType;         // 0x1c  cXObject::GetType, the key of the category map
    // 0x1e: variables 8, 0x19, 0x1d, 0x22, 1, 0, 0x42 and 0x27, in that order
    // (s_indexLookup); Initialize fills them.
    s16 mCached[8];

    static int s_bTaggedGraphicField;
    static int s_serializing;     // 0x49283C  while set, operator[] skips mCached
    static s8 s_indexLookup[72];  // 0x492848  variable number to mCached slot, or -1
    static s16 s_InvalidReference; // 0x4BA068  what operator[] returns for a missing variable
    static CategoryMap s_CategoryVariableMapSet; // 0x5108B8

    const s16 &operator[](int index) const;
    int Contains(int index);
    const s16 *WriteVar(int index, s16 value);
    void Initialize(cXObject *object); // 0x214FB8
    // Reset keeps a copy across Reset() to restore nine variables from it.
    EdithVariableSet();
    EdithVariableSet(const EdithVariableSet &other); // 0x214EB0
    ~EdithVariableSet();                             // 0x254228
    void Reset();                                    // 0x2190E0
    void ReconStream(ReconBuffer *buffer, int version); // 0x216D00

    static VariableMap *GetCategoryVariableMap(u16 type); // 0x219860
    int ReconKeyBitSet(ReconBuffer *buffer, VariableMap::iterator it); // 0x218F68
};

#endif
