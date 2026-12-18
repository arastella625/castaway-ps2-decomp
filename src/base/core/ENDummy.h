#ifndef BASE_CORE_ENDUMMY_H
#define BASE_CORE_ENDUMMY_H

#pragma interface

#include "base/core/TArray.h"
#include "common/EVec3.h"

class EFile;
class EStream;

// Stand-in names: one point of each. Only the copies in their TArray are known.
struct ENDummyPoint {
    int field_0x0;    // 0x00
    EVec3 field_0x4;  // 0x04
    EMat4 field_0x10; // 0x10
    f32 field_0x50[4]; // 0x50
};
struct ENCameraPoint {
    int field_0x0;    // 0x00
    EVec3 field_0x4;  // 0x04
    EMat4 field_0x10; // 0x10
};

// Wii: ENDummy, the attachment points of one name in a scene file. PS2 keeps the vptr after the
// fields, at 0x54; vtable 0x4FE488. CameraDirector::AttachDummy takes the first point's matrix.
class ENDummy {
public:
    char mName[0x40]; // 0x00
    int field_0x40;   // 0x40
    int field_0x44;   // 0x44
    TArray<ENDummyPoint, TArrayDefaultAllocator> mPoints; // 0x48
    // vptr 0x54

    ENDummy();          // 0x3DCBF8
    virtual ~ENDummy(); // 0x3DCC40
    virtual void Read(EStream &stream);  // 0x3C8E80
    virtual void Read(EFile *file);       // 0x3C9108
    virtual void Read(u8 *data);          // 0x3C9320
    virtual void Write(EStream &stream); // 0x3C8C18
};

// Wii: ENCamera, the same for a camera's path; vtable 0x4FE450.
class ENCamera {
public:
    char mName[0x40]; // 0x00
    int field_0x40;   // 0x40
    int field_0x44;   // 0x44
    TArray<ENCameraPoint, TArrayDefaultAllocator> mPoints; // 0x48
    // vptr 0x54

    ENCamera();          // 0x3DCCB0
    virtual ~ENCamera(); // 0x3DCCF8
    virtual void Read(EStream &stream);  // 0x3C96A0
    virtual void Read(EFile *file);       // 0x3C9838
    virtual void Read(u8 *data);          // 0x3C9990
    virtual void Write(EStream &stream); // 0x3C94F0
};

#endif
