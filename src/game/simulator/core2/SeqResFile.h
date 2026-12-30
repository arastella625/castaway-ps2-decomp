#ifndef GAME_SIMULATOR_CORE2_SEQRESFILE_H
#define GAME_SIMULATOR_CORE2_SEQRESFILE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/core/ChainResFile.h"
#include "game/simulator/utility/StackString.h"

// Wii: SeqResFile, a ChainResFile over a sequence of files, and the kinds of it the game
// opens. Each overrides _dyncastimpl with its own class ID.
class SeqResFile : public ChainResFile {
public:
    // Wii: SeqResFile::OpenSpec, one file of the sequence: its kind, then the extension put on the
    // name. Kind 2 is a plain IFF file, 3 and 4 the one the behaviours are read from.
    struct OpenSpec {
        int mType;                 // 0x00
        StackString<8> mExtension; // 0x04
    };
    OpenSpec mSpecs[1]; // 0xd0  the last has kind 0; how many the class holds is open

    iResFile *_dyncastimpl(SCID id); // 0xE
    int Create(const StringBuffer &name); // 0x1BE1C0
    int Delete(const StringBuffer &name); // 0x1BE448
    int Open(const StringBuffer &name); // 0x1BE600, by EdithResFile::Open's call
    int Close();
    void GetFileName(StringBuffer &name);
    // 0x1E0490: StdResFile's and ObjResFile's destructors call it (the names list has it as
    // EdithResFile's, whose Wii destructor also calls SeqResFile's).
    virtual ~SeqResFile();

    // Wii's names; PS2 inlines all four in the three functions above. SeqResFile.cpp has them.
    inline iResFile *MakeResFile(int type); // name ours
    inline int CreateIResFile(iResFile *file, const StringBuffer &name, int index, int &count,
                              StackString<32> **failed);
    inline int DeleteIResFile(iResFile *file, const StringBuffer &name, int index);
    inline int OpenIResFile(iResFile *file, const StringBuffer &name, int index, int *opened);
};

class StdResFile : public SeqResFile {
public:
    iResFile *_dyncastimpl(SCID id); // 0xD
    int Open(const StringBuffer &name); // 0x1C16E8
    // No destructor declared: the game's (0x1D91E8) is the implicit one, which g++ emits
    // without the vtable store an empty declared one has. It goes to a link-once section,
    // which tools/verify.py does not read, so it is not listed.
};

// Wii: an object file, which tells the object folder when it opens and closes. Its vtable is
// 0x4B7B00 (the destructor stores it).
class ObjResFile : public StdResFile {
public:
    iResFile *_dyncastimpl(SCID id); // 0xC
    int Open(const StringBuffer &name);
    ~ObjResFile();
};

// Wii: EdithResFile, the editor's resource file.
class EdithResFile : public SeqResFile {
public:
    int Open(const StringBuffer &name);
};

#endif
