#ifndef APTSCRIPTCOLOUR_H
#define APTSCRIPTCOLOUR_H

#pragma interface

#include "AptObject.h"

class AptCIH;

// Wii: AptScriptColour (type 0x1A), Flash's Color object: the colour transform of a clip.
class AptScriptColour : public AptObject {
public:
    AptCIH *mClip; // 0x24: 0 if it was made for something else

    AptScriptColour(AptValue *clip); // 0x3AE170

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3AE450
    virtual void DestroyGCPointers();        // 0x3AF3E8
    virtual void RegisterReferences() const; // 0x3AF3A0
    virtual ~AptScriptColour(); // 0x3AE2E0

    static AptValue *sMethod_setRGB(AptValue *self, int count);       // 0x3AE838
    static AptValue *sMethod_getRGB(AptValue *self, int count);       // 0x3AE928
    static AptValue *sMethod_getTransform(AptValue *self, int count); // 0x3AEA50
    static AptValue *sMethod_setTransform(AptValue *self, int count); // 0x3AF138

    static void CleanNativeFunctions(); // 0x3AE350

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_setRGB; // 0x49F5D0
    static AptValue *psMethod_getRGB; // 0x49F5D4
    static AptValue *psMethod_getTransform; // 0x49F5D8
    static AptValue *psMethod_setTransform; // 0x49F5DC
};

#endif
