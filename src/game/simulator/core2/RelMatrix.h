#ifndef GAME_SIMULATOR_CORE2_RELMATRIX_H
#define GAME_SIMULATOR_CORE2_RELMATRIX_H

#include "common/types.h"

class ReconBuffer;

// Wii: RelMatrix, the relationship interface RelMatrixImpl implements: a row of values for each
// key (a neighbour or object ID). Its vtable (0x4B8960) has the destructor and then only
// __pure_virtual. The slot names come from the Wii's __vt__13RelMatrixImpl, which lines up one
// for one with the PS2 RelMatrixImpl vtable (0x4B6EF0, checked by tools/verify_vtables.py).
// OwnableItem keeps ownership points as value 0 of each owner's row; Neighborhood removes a
// neighbour's row from everyone, then clears the neighbour's own matrix.
class RelMatrix {
public:
    // Inline: RelMatrixImpl's destructor only stores this vtable.
    virtual ~RelMatrix() {}                                 // 0
    virtual int Init();                                     // 1
    virtual void CopyTo(RelMatrix &other);                  // 2
    virtual int GetArraySize(int key);                      // 3
    virtual void SetArraySize(int key, int size);           // 4
    virtual void RemoveArray(int key);                      // 5
    virtual void Clear();                                   // 6
    virtual int GetValue(int key, int index);               // 7
    virtual void SetValue(int key, int index, int value);   // 8
    virtual void DoStream(ReconBuffer *buffer, int version); // 9  cXObject::ReconStream
    virtual int CountKeys();                                // 10
    virtual int GetNthKey(int n);                           // 11

    // Wii's names. The only way the game makes one: a RelMatrixImpl.
    static RelMatrix *CreateInstance();            // 0x1DF4E8
    static void DestroyInstance(RelMatrix *matrix); // 0x1DF528
};

// Wii: counters for a statistics log the PS2 build doesn't print.
extern int numMatricies; // 0x4923C0
extern int numKeys;      // 0x4923C4
extern int numEntries;   // 0x4923C8
void ResetRelMatrixStats(); // 0x1DF790
void LogRelMatrixStats();   // 0x1DF7B0

#endif
