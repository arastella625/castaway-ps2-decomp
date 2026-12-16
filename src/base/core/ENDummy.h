#ifndef BASE_CORE_ENDUMMY_H
#define BASE_CORE_ENDUMMY_H

#pragma interface

#include "base/core/TArray.h"

class EFile;
struct ENDummyPoint;
struct ENCameraPoint;

// Wii: ENDummy, the attachment points of one name in a scene file. PS2 keeps the vptr after the
// fields, at 0x54; vtable 0x4FE488. game/CameraDirector.h has its own smaller view.
class ENDummy {
public:
    char mName[0x40]; // 0x00
    int field_0x40;   // 0x40
    int field_0x44;   // 0x44
    TArray<ENDummyPoint, TArrayDefaultAllocator> mPoints; // 0x48
    // vptr 0x54

    ENDummy();          // 0x3DCBF8
    virtual ~ENDummy(); // 0x3DCC40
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
};

#endif
