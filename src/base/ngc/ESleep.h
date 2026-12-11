#ifndef BASE_NGC_ESLEEP_H
#define BASE_NGC_ESLEEP_H

#include "common/types.h"

// Wii: ESleep, which only sleeps the calling thread. The PS2's three functions read no field.
class ESleep {
public:
    ESleep();                      // 0x3E20B0
    ~ESleep();                     // 0x3E20B8
    void Sleep(u32 milliseconds);  // 0x3E20E0
};

#endif
