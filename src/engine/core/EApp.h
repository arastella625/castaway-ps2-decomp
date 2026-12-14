#ifndef ENGINE_CORE_EAPP_H
#define ENGINE_CORE_EAPP_H

#include "common/types.h"

// Wii: EApp, the application thread (an EThread). Its constructor (0x3E3F00) stores the vptr at
// 0x20. Only GetAppName is placed; it is virtual on Wii (ESimsApp overrides it), but the slot
// is not checked, so it is declared plain here.
class EApp {
public:
    const char *GetAppName(); // 0x3E3E68
};

#endif
