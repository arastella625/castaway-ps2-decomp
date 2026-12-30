#ifndef APTSOUND_H
#define APTSOUND_H

#pragma interface

#include "AptObject.h"

class AptCIH;
class AptCharacter;

// Wii: AptSound (AptSound.cpp), Flash's Sound object (type 0x15): a sound that a clip's movie
// exports by name. PS2 vtable 0x4ECB28; 48 bytes.
class AptSound : public AptObject {
public:
    AptCharacter *mOwner;      // 0x24: the movie of the clip it was made for
    void *mSound;              // 0x28: the exported sound, 0 until attachSound finds one
    const char *mName;         // 0x2C: the name it is exported under

    AptSound(AptCIH *clip); // 0x3A4030

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3A4360
    virtual ~AptSound(); // 0x3A4640

    static AptValue *sMethod_attachSound(AptValue *self, int count); // 0x3A4188
    static AptValue *sMethod_start(AptValue *self, int count);       // 0x3A42F0
    static AptValue *sMethod_stop(AptValue *self, int count);        // 0x3A4350: does nothing

    static void CleanNativeFunctions(); // 0x3A40C0

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_attachSound; // 0x49EB88
    static AptValue *psMethod_start; // 0x49EB8C
    static AptValue *psMethod_stop; // 0x49EB90
};

#endif
