#include "game/simulator/core2/SeqResFile.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/StackString.h"

// BUG: each falls back on a virtual call of _dyncastimpl through the base, which lands on the
// same override again, so an ID the class does not answer recurses until the stack runs out.
// Both builds compile it as a call through vtable slot 1; the base's own body is never reached.

iResFile *SeqResFile::_dyncastimpl(SCID id)
{
    if (id == 0xe)
        return this;
    return ((iResFile *)this)->_dyncastimpl(id);
}

iResFile *StdResFile::_dyncastimpl(SCID id)
{
    if (id == 0xd)
        return this;
    return ((SeqResFile *)this)->_dyncastimpl(id);
}

iResFile *ObjResFile::_dyncastimpl(SCID id)
{
    if (id == 0xc)
        return this;
    return ((SeqResFile *)this)->_dyncastimpl(id);
}

int ObjResFile::Open(const StringBuffer &name)
{
    int result = StdResFile::Open(name);
    if (result == 0)
        GetObjectFolder()->CreatingResFile(this);
    return result;
}

ObjResFile::~ObjResFile()
{
    GetObjectFolder()->DeletingResFile(this);
}

int EdithResFile::Open(const StringBuffer &name)
{
    int result = SeqResFile::Open(name);
    if (result != 0)
        return result;
    return 0;
}

// ChainResFile closes its files; the sequence then deletes them.
int SeqResFile::Close()
{
    int result = ChainResFile::Close();
    while (CountFiles()) {
        iResFile *file = GetFile(0);
        RemoveFile(file);
        delete file;
    }
    return result;
}

// The first file's name without its extension.
void SeqResFile::GetFileName(StringBuffer &name)
{
    if (ValidFile()) {
        StackString<260> path;
        StackString<260> extension;
        GetFile(0)->GetFileName(path);
        ExtractExtension(path, name, extension);
    }
}

// Deletes its files, last first.
SeqResFile::~SeqResFile()
{
    for (int i = CountFiles() - 1; i >= 0; i--) {
        iResFile *file = GetFile(i);
        RemoveFile(file);
        delete file;
    }
}