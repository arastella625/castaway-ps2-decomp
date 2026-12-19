#ifndef APTGLOBAL_H
#define APTGLOBAL_H

#pragma interface

#include "AptObject.h"

// Wii: AptGlobal, the script's _global object. Only its inline lookup is declared.
class AptGlobal : public AptObject {
public:
    AptGlobal();
    AptValue *Lookup(const EAStringC *name) const { return mHash.Lookup(name); }
};

extern AptGlobal *gpGlobalGlobalObject; // 0x49F5CC

#endif
