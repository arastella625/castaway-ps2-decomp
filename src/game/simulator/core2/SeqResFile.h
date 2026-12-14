#ifndef GAME_SIMULATOR_CORE2_SEQRESFILE_H
#define GAME_SIMULATOR_CORE2_SEQRESFILE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/core/ChainResFile.h"

// Wii: SeqResFile, a ChainResFile over a sequence of files, and the kinds of it the game
// opens. Each overrides _dyncastimpl with its own class ID.
class SeqResFile : public ChainResFile {
public:
    iResFile *_dyncastimpl(SCID id); // 0xE
    int Create(const StringBuffer &name);
    int Delete(const StringBuffer &name);
    int Open(const StringBuffer &name); // 0x1BE600, by EdithResFile::Open's call
    int Close();
    void GetFileName(StringBuffer &name);
    // 0x1E0490: StdResFile's and ObjResFile's destructors call it (the names list has it as
    // EdithResFile's, whose Wii destructor also calls SeqResFile's).
    virtual ~SeqResFile();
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
