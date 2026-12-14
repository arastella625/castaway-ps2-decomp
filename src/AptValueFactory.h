#ifndef APTVALUEFACTORY_H
#define APTVALUEFACTORY_H

class AptValue;

// Wii: AptValueFactory (AptValueFactory.cpp), which makes Flash values. Only what callers use
// is declared.
class AptValueFactory {
public:
    // A string value; on Wii a tail call to AptString::Create.
    static AptValue *CreateString(const char *text); // 0x3ACF98
};

#endif
