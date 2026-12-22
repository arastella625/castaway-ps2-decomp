#ifndef GAME_SIMULATOR_UTILITY_STRINGBUFFER_H
#define GAME_SIMULATOR_UTILITY_STRINGBUFFER_H

#include "common/types.h"
#include "common/StringFunctions.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class StringBuffer {
public:
    u32 field_0x0; // 0x00  the text, a buffer the owner gives
    int mCapacity; // 0x04  Wii: capacity(); the text is cut to one less

    // Declared so that classes holding a StringBuffer keep implicit constructors; not defined.
    StringBuffer();
    StringBuffer(char *buffer, u32 capacity); // 0x262B80
    const char *c_str() const;
    u32 buffer();
    void copy(const StringBuffer &other); // 0x262D98
    void append(const char *text, int count); // 0x262BE0, -1 for the whole string
    void append(const StringBuffer &other, int count); // 0x262DC0
    void copy(const char *text);          // 0x262CE8
    int length() const;                   // 0x262BB0, strlen of the text
    void erase();                         // 0x262BD0, an empty string
    int compare(const StringBuffer &other) const;       // 0x262EB8, strcmp
    int compareNoCase(const StringBuffer &other) const; // 0x262ED8
    // The first count characters without case (ASCII only), then the length difference.
    int compareNoCase(const char *text, int count) const; // 0x262F20
    char charAt(int index) const;         // 0x262FE0, 0 out of range
    void appendChar(char c);              // 0x263040
    void appendNum(int value);            // 0x2630F0, as %d

    // The game has erase and append both as functions and inlined (copy inlines both, the
    // constructor calls erase), so the inline bodies have their own names.
    void EraseInline() { *(char *)field_0x0 = 0; }
    inline void AppendInline(const char *text, int count); // StringBuffer.cpp
};

// Wii's name: a path's last part without its extension.
void ExtractFileName(const StringBuffer &path, StringBuffer &name); // 0x2601E8
// Wii's name; the path without its extension, then the extension (SeqResFile::GetFileName).
void ExtractExtension(const StringBuffer &path, StringBuffer &name, StringBuffer &extension); // 0x260350

#endif
