#ifndef BASE_CORE_ESTREAM_H
#define BASE_CORE_ESTREAM_H

#pragma interface

#include "common/types.h"

class EFile;
class EStorable;
class ENodeList;
class ERedBlackTree;
class NLIteratorPtrType;
struct EVec3;
struct EBound3;
struct EMat4;
struct EBoundSphere;

// Wii: EStream, the base of the engine's streams. PS2 keeps the vptr after the fields, at
// 0x18, where the string operators read it; the slots are Wii's order.
//
// An object graph goes out as a structure: WriteStructure writes the root, each pointer inside it
// is written as the object's address and noted, and the objects the notes lead to follow. At the
// end every pointer is patched to the object's number, counted from 1 (0 is null). ReadStructure
// makes all the objects first, so a pointer reads as an index into mObjects.
class EStream {
public:
    int mInStructure;            // 0x00  set while either of the two runs
    ENodeList *mPointers;        // 0x04  writing: where in the stream each pointer is
    ENodeList *mPending;         // 0x08  writing: objects still to write
    NLIteratorPtrType *mPlace;   // 0x0c  writing: the one in mPending new ones go before, or null for the end
    ERedBlackTree *mNumbers;     // 0x10  writing: object to number, -1 until it has one
    EStorable **mObjects;        // 0x14  reading
    // vptr 0x18

    EStream() { mInStructure = false; }
    virtual ~EStream() {}
    virtual int ReadString(char *buffer, int size);
    virtual int WriteString(const char *text);
    virtual EFile *GetFile();
    virtual int GetPos() const = 0;
    virtual int Read(void *buffer, int size) = 0;
    virtual int Write(const void *buffer, int size) = 0;

    EStorable *ReadStructure(u32 count); // 0x3D1588
    int WriteStructure(EStorable &root);  // 0x3D0C68  returns how much it wrote
};

EStream &operator<<(EStream &stream, EStorable *object);
EStream &operator>>(EStream &stream, EStorable *&object);
EStream &operator<<(EStream &stream, const EVec3 &vec);
EStream &operator>>(EStream &stream, EVec3 &vec);
EStream &operator<<(EStream &stream, const EBound3 &box);
EStream &operator>>(EStream &stream, EBound3 &box);
EStream &operator<<(EStream &stream, const EBoundSphere &sphere);
EStream &operator>>(EStream &stream, EBoundSphere &sphere);
EStream &operator<<(EStream &stream, const EMat4 &mat); // 0x3DB3F8
EStream &operator>>(EStream &stream, EMat4 &mat);       // 0x3DB4A0

// Wii names, inlined on PS2. The argument's own copy is what gets written.
inline EStream &operator<<(EStream &stream, f32 value)
{
    stream.Write(&value, 4);
    return stream;
}
inline EStream &operator>>(EStream &stream, f32 &value)
{
    stream.Read(&value, 4);
    return stream;
}
inline EStream &operator<<(EStream &stream, u32 value)
{
    stream.Write(&value, 4);
    return stream;
}
inline EStream &operator>>(EStream &stream, u32 &value)
{
    stream.Read(&value, 4);
    return stream;
}
inline EStream &operator<<(EStream &stream, int value)
{
    stream.Write(&value, 4);
    return stream;
}
inline EStream &operator>>(EStream &stream, int &value)
{
    stream.Read(&value, 4);
    return stream;
}
inline EStream &operator<<(EStream &stream, u16 value)
{
    stream.Write(&value, 2);
    return stream;
}
inline EStream &operator>>(EStream &stream, u16 &value)
{
    stream.Read(&value, 2);
    return stream;
}

#endif
