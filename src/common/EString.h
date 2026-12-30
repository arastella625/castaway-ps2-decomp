#ifndef COMMON_ESTRING_H
#define COMMON_ESTRING_H

#include "common/types.h"

// Wii: EString. One pointer to the characters; an empty string points at the shared
// EString::m_null. Only what the decompiled code uses is declared so far.
//
// The inline bodies below are the Wii build's, which keeps each one as a small function
// (__ct__7EStringFv, __ct__7EStringFPCc, __ct__7EStringFRC7EString, __dt__7EStringFv).
// The PS2 build inlines them, so only the helpers they call have addresses.
#include "base/core/engine/dependencies/EAHeap.h"

template <class T, class Allocator> class TArray;
class TArrayDefaultAllocator;

class EString {
public:
    char *data; // 0x00

    // Wii: __nw__7EStringFUl; inline on PS2, while the delete has a copy that is called.
    static void *operator new(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }
    static void *operator new(unsigned int size, void *place) { return place; }
    static void operator delete(void *string); // 0x342F28

    EString() { SetToNull(); }
    EString(const char *text) { MakeCopy(text); }
    // Writes the number as text. `return 0;` from a function that returns EString picks
    // this constructor, so it gives the string "0", not an empty one.
    EString(int number)
    {
        SetToNull();
        Convert(number);
    }
    // The copy constructor is why the game returns EString through a hidden pointer: this
    // compiler only does that for a class that has one.
    EString(const EString &other) { MakeCopy(other); }
    // Wii: __ct__7EStringFPCcPCc, the two strings joined. Out of line on PS2 (0x3DE3C8),
    // where the operator+ below inline into calls to it (EResourceManager::CalcPath).
    EString(const char *first, const char *second);
    ~EString() { Deallocate(data); }

    EString &operator=(const char *text); // 0x3DE5E0
    // Wii keeps __as__7EStringFRC7EString; PS2 passes the other's characters to the
    // const char * form (CalcPath).
    EString &operator=(const EString &other) { return *this = other.data; }
    EString operator+(const EString &other) const { return EString(data, other.data); }
    EString operator+(const char *text) const { return EString(data, text); }
    EString &operator+=(const char *text); // 0x3DE970
    EString Left(int count) const; // 0x3DE8B0
    EString Mid(int start, int count) const; // 0x3DE838: to the end when count is -1
    void SlashesToBackslashes();             // 0x3DEDC0, our name
    EString &ReplaceReserved();              // 0x3DECB8, our name
    int Compare(const char *text) const;       // 0x3DE778: null text is empty text
    int CompareNoCase(const char *text) const; // 0x3DE7D8
    // Wii: finds the next run of characters from `start` that are not in `separators`; false when
    // there is none. PS2 inlines it in Tokenize.
    inline bool GetNextTokenInString(const char *separators, u32 &start, u32 &end) const;
    // Wii: adds each part of the string to the array and returns the array's new count.
    int Tokenize(const char *separators, TArray<EString, TArrayDefaultAllocator> &tokens) const; // 0x3D1CB8
    // The name after the last '/' or ':', with backslashes read as slashes.
    EString ExtractFilename() const; // 0x3DEBD8

    // Out of line in the PS2 game, at 0x141AF0, although c_str is inlined.
    operator const char *() const;
    const char *c_str() const { return data; }

    const char *Format(const char *format, ...); // 0x3D1FB8  returns the text
    EString &MakeLegalSymbolName(); // 0x3DED30
    EString &Convert(int number); // 0x3DE9E8: the number as decimal text

    void SetToNull();                  // points data at m_null
    void MakeCopy(const char *text);   // allocates a copy; null or empty text gives m_null
    void Deallocate(char *characters); // frees the buffer unless it is m_null
    void FreeBuffer(char *characters); // 0x3DE508: frees to the main heap
    char *AllocBuffer(int size);       // 0x3DE4D0: from the main heap
    int GetLength() const;             // strlen
    void Empty();                      // 0x3DE730: frees the buffer and points at m_null
    EString &MakeUpper();
    EString &MakeLower();

    static char m_null[]; // 0x49FD48, the empty string every null EString points at
};

class EStream;
class EFile;
// Wii: the stream operators for strings (base/core).
EStream &operator<<(EStream &stream, const EString &text); // 0x3DEAC0
EStream &operator>>(EStream &stream, EString &text);       // 0x3DEB00
EFile &operator>>(EFile &file, EString &text);             // 0x3D9C18

#endif
