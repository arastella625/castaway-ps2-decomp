#ifndef APTNATIVESTRING_H
#define APTNATIVESTRING_H

class EAStringC;

// Apt's own name for its string class. The game's __PRETTY_FUNCTION__ strings say "const
// AptNativeString" for every const one and "EAStringC" for the others (AptLinker::Load has
// both). The compiler keeps one const version of a type, under the name it was first written
// with, so this has to come before anything that says "const EAStringC".
typedef EAStringC AptNativeString;
typedef const AptNativeString *AptNativeStringPtr;

#endif
