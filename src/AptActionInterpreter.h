#ifndef APTACTIONINTERPRETER_H
#define APTACTIONINTERPRETER_H

#include "common/types.h"
#include "AptValue.h"

class AptActionSetup;
class AptCIH;

// Wii: NameStringType, which form of a clip's name _getNameString writes. getName asks for 1.
enum NameStringType {
    NameStringType_Unnamed
};

// Wii: a clip's path name, written into name.
void _getNameString(AptCIH *cih, EAStringC &name, NameStringType type); // 0x367188

#define APTACTIONS_H_FILE APT_SOURCE_DIR "_AptActions.h"

// Wii: AptActionInterpreter (AptActionInterpreter.cpp), the ActionScript bytecode
// interpreter. Only what the matched functions use is placed.
class AptActionInterpreter {
public:
    u8 pad_0x0[0x54];
    AptValue *mThrownValue; // 0x54: what a throw action left, released after the run

    // Wii: opens a register frame for a run of actions and returns the old frame's base,
    // which CleanupAfterExecution gives back.
    void *PrepareForExecution(AptActionSetup *setup);              // 0x3685C0
    void CleanupAfterExecution(void *base, AptActionSetup *setup); // 0x3685E0
    static void getName(AptCIH *cih, EAStringC &name);             // 0x367500
    static void getName2(AptCIH *cih, EAStringC &name);            // 0x3673B8
    // Wii: the member called name, looked up from the two scopes.
    static AptValue *getObject(AptValue *scope, AptValue *context, const EAStringC *name); // 0x3651E0
    // Wii: a clip or an object stands for itself; a string names a member to look up.
    // Anything else leaves *object alone.
    static void valueToObject(AptValue *scope, AptValue *context, AptValue *value, AptValue **object); // 0x367D80

    // Out of line on Wii (_AptActions.h); inlined on PS2.
    int hasThrownValue() const { return mThrownValue != 0; }
    AptValue *getThrownValue() const { return mThrownValue; }
    void clearThrownValue()
    {
        mThrownValue->Release(__PRETTY_FUNCTION__, APTACTIONS_H_FILE, 0x297);
        mThrownValue = 0;
    }
};

#endif
