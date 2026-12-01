#ifndef BASE_CORE_ESTREAM_H
#define BASE_CORE_ESTREAM_H

#include "common/types.h"

class EFile;

// Wii: EStream, the base of the engine's streams. PS2 keeps the vptr after the fields, at
// 0x18, where the string operators read it; the slots are Wii's order.
class EStream {
public:
    u8 pad_0x0[0x18];
    // vptr 0x18

    virtual ~EStream();
    virtual int ReadString(char *buffer, int size);
    virtual int WriteString(const char *text);
    virtual EFile *GetFile();
};

#endif
